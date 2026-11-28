#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <dlfcn.h>
#include <link.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

enum {
    GAME_WIDTH = 800,
    GAME_HEIGHT = 480,
    OUTPUT_WIDTH = 640,
    OUTPUT_HEIGHT = 480,
    GAME_ADDRESS = 0xc50d8,
    MENU_ADDRESS = 0xe1364,
    SCORE_ENTRY_MENU = 4,
    SCORE_NAME_CAPACITY = 13,
    GAME_STRING_SIZE = 0x5a818,
    GAME_STRING_APPEND = 0x5c1f0,
    GAME_STRING_ERASE = 0x5bb84,
    GAME_PRINT_TEXT = 0xed90,
    KEY_PRESS = 2,
    KEY_RELEASE = 3,
    EGL_SUCCESS_CODE = 0x3000,
    EGL_NOT_INITIALIZED_CODE = 0x3001,
    EGL_BAD_MATCH_CODE = 0x3009,
    EGL_BAD_NATIVE_WINDOW_CODE = 0x300b
};

/* Layouts read directly by the original ARM code, checked against its debug information. */
typedef struct {
    unsigned char unused[8];
    uint32_t root;
    unsigned char rest[68];
} PandoraScreen;

typedef struct {
    unsigned char unused[0x84];
    int32_t default_screen;
    int32_t screen_count;
    PandoraScreen *screens;
} PandoraDisplay;

typedef struct {
    int32_t type;
    unsigned char unused[48];
    uint32_t code;
    unsigned char rest[40];
} PandoraKeyEvent;

typedef struct {
    int32_t left_x, left_y, right_x, right_y;
    uint8_t a, b, x, y, up, down, left, right, l, r, start, select;
} PandoraController;

typedef struct {
    uint8_t quit, paused, unpausing;
    unsigned char unused[41];
    int32_t mode;
    unsigned char gameplay_data[0x1c1b8 - 48];
    int32_t gameplay_mode;
} PandoraGameState;

typedef struct {
    unsigned char unused[0x110];
    int32_t selection, mode;
    unsigned char entry_data[0x1d0 - 0x118];
    char *current_entry;
} PandoraMenuState;

_Static_assert(offsetof(PandoraScreen, root) == 8 && sizeof(PandoraScreen) == 80, "Pandora screen ABI");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PandoraDisplay, screens) == 0x8c, "Pandora display ABI");
#endif
_Static_assert(offsetof(PandoraKeyEvent, code) == 0x34 && sizeof(PandoraKeyEvent) == 96, "Pandora keyboard ABI");
_Static_assert(offsetof(PandoraController, start) == 26 && sizeof(PandoraController) == 28, "Pandora controller ABI");
_Static_assert(offsetof(PandoraGameState, mode) == 44, "Pandora game state ABI");
_Static_assert(offsetof(PandoraGameState, gameplay_mode) == 0x1c1b8, "Pandora game type ABI");
_Static_assert(offsetof(PandoraMenuState, mode) == 0x114, "Pandora menu ABI");
_Static_assert(offsetof(PandoraMenuState, current_entry) == 0x1d0, "Pandora name editor ABI");

static PandoraScreen screen = { .root = 1 };
static PandoraDisplay display = { .screen_count = 1, .screens = &screen };
static volatile PandoraGameState *game;
static volatile PandoraMenuState *menu;
static SDL_Window *window;
static SDL_GLContext context;
static SDL_GameController *pad;
static int pad_uses_mister_layout;
static int video_ready;
static int startup_synchronized;
static int egl_error = EGL_SUCCESS_CODE;
static int config_token, surface_token;
static uint8_t keys[SDL_NUM_SCANCODES];
static struct {
    uint8_t type, code;
} key_events[64];
static unsigned key_head, key_count;

static const char name_characters[] = "abcdefghijklmnopqrstuvwxyz0123456789";
static struct {
    int active, character;
    unsigned buttons;
    Uint32 repeat_at;
} name_entry;

static struct {
    int enabled, requested_mode;
    unsigned frames, menu_frames, play_frames;
    Uint32 first_frame, first_play_frame;
} smoke;

/* The original executable loads SDL 1.2. Resolve SDL2 on its own handle because
   names shared by the two libraries can have different signatures and layouts. */
#define SDL2_FUNCTIONS(X)                 \
    X(SDL_CreateWindow)                   \
    X(SDL_DestroyWindow)                  \
    X(SDL_GameControllerClose)            \
    X(SDL_GameControllerGetAttached)      \
    X(SDL_GameControllerGetAxis)          \
    X(SDL_GameControllerGetButton)        \
    X(SDL_GameControllerOpen)             \
    X(SDL_GetError)                       \
    X(SDL_GetTicks)                       \
    X(SDL_GL_CreateContext)              \
    X(SDL_GL_DeleteContext)              \
    X(SDL_GL_GetDrawableSize)            \
    X(SDL_GL_MakeCurrent)                 \
    X(SDL_GL_SetAttribute)                \
    X(SDL_GL_SetSwapInterval)             \
    X(SDL_GL_SwapWindow)                  \
    X(SDL_InitSubSystem)                  \
    X(SDL_IsGameController)               \
    X(SDL_JoystickNameForIndex)           \
    X(SDL_NumJoysticks)                   \
    X(SDL_PollEvent)                      \
    X(SDL_QuitSubSystem)                  \
    X(SDL_SetHint)                        \
    X(SDL_SetHintWithPriority)            \
    X(SDL_ShowCursor)

static struct {
#define DECLARE_SDL2(name) __typeof__(&name) name;
    SDL2_FUNCTIONS(DECLARE_SDL2)
#undef DECLARE_SDL2
} sdl;

static int load_sdl(void)
{
    void *handle = dlopen("libSDL2-2.0.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!handle) {
        fprintf(stderr, "sgd: loading Pinedra SDL2: %s\n", dlerror());
        return 0;
    }
#define LOAD_SDL2(name)                                                               \
    sdl.name = (__typeof__(sdl.name))dlsym(handle, #name);                             \
    if (!sdl.name) {                                                                   \
        fprintf(stderr, "sgd: finding %s in Pinedra SDL2: %s\n", #name, dlerror());      \
        dlclose(handle);                                                               \
        return 0;                                                                      \
    }
    SDL2_FUNCTIONS(LOAD_SDL2)
#undef LOAD_SDL2
    return 1;
}
#undef SDL2_FUNCTIONS

/* Xorg keycodes used by the original high-score keyboard entry screen. */
static const uint8_t x_keycodes[SDL_NUM_SCANCODES] = {
    [SDL_SCANCODE_1] = 10, [SDL_SCANCODE_2] = 11, [SDL_SCANCODE_3] = 12,
    [SDL_SCANCODE_4] = 13, [SDL_SCANCODE_5] = 14, [SDL_SCANCODE_6] = 15,
    [SDL_SCANCODE_7] = 16, [SDL_SCANCODE_8] = 17, [SDL_SCANCODE_9] = 18,
    [SDL_SCANCODE_0] = 19, [SDL_SCANCODE_BACKSPACE] = 22,
    [SDL_SCANCODE_Q] = 24, [SDL_SCANCODE_W] = 25, [SDL_SCANCODE_E] = 26,
    [SDL_SCANCODE_R] = 27, [SDL_SCANCODE_T] = 28, [SDL_SCANCODE_Y] = 29,
    [SDL_SCANCODE_U] = 30, [SDL_SCANCODE_I] = 31, [SDL_SCANCODE_O] = 32,
    [SDL_SCANCODE_P] = 33, [SDL_SCANCODE_RETURN] = 36,
    [SDL_SCANCODE_A] = 38, [SDL_SCANCODE_S] = 39, [SDL_SCANCODE_D] = 40,
    [SDL_SCANCODE_F] = 41, [SDL_SCANCODE_G] = 42, [SDL_SCANCODE_H] = 43,
    [SDL_SCANCODE_J] = 44, [SDL_SCANCODE_K] = 45, [SDL_SCANCODE_L] = 46,
    [SDL_SCANCODE_Z] = 52, [SDL_SCANCODE_X] = 53, [SDL_SCANCODE_C] = 54,
    [SDL_SCANCODE_V] = 55, [SDL_SCANCODE_B] = 56, [SDL_SCANCODE_N] = 57,
    [SDL_SCANCODE_M] = 58
};

static void queue_key(const SDL_KeyboardEvent *event)
{
    const unsigned scan = (unsigned)event->keysym.scancode;
    if (scan >= SDL_NUM_SCANCODES)
        return;
    keys[scan] = event->type == SDL_KEYDOWN;
    if (!x_keycodes[scan])
        return;

    const unsigned capacity = sizeof(key_events) / sizeof(key_events[0]);
    if (key_count == capacity) {
        key_head = (key_head + 1) % capacity;
        --key_count;
    }
    const unsigned slot = (key_head + key_count) % capacity;
    key_events[slot].type = keys[scan] ? KEY_PRESS : KEY_RELEASE;
    key_events[slot].code = x_keycodes[scan];
    ++key_count;
}

static void pump_events(void)
{
    SDL_Event event;
    while (sdl.SDL_PollEvent(&event)) {
        if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
            queue_key(&event.key);
        } else if (event.type == SDL_QUIT) {
            game->quit = 1;
        } else if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            memset(keys, 0, sizeof(keys));
        }
    }
}

static void close_controller(void)
{
    if (pad) {
        sdl.SDL_GameControllerClose(pad);
        pad = NULL;
    }
    pad_uses_mister_layout = 0;
}

static void open_controller(void)
{
    if (pad && sdl.SDL_GameControllerGetAttached(pad))
        return;
    close_controller();

    for (int device = 0; device < sdl.SDL_NumJoysticks(); ++device) {
        const char *name = sdl.SDL_JoystickNameForIndex(device);
        if (name && strcmp(name, "MiSTer gamepad") == 0 && sdl.SDL_IsGameController(device)) {
            pad = sdl.SDL_GameControllerOpen(device);
            if (pad) {
                pad_uses_mister_layout = 1;
                return;
            }
        }
    }
    for (int device = 0; device < sdl.SDL_NumJoysticks(); ++device) {
        if (sdl.SDL_IsGameController(device)) {
            pad = sdl.SDL_GameControllerOpen(device);
            if (pad)
                return;
        }
    }
}

static int axis(SDL_GameControllerAxis which, int negative, int positive)
{
    enum { DEADZONE = 4000 };
    const int keyboard = positive - negative;
    if (keyboard)
        return keyboard * 256;

    const int value = pad ? sdl.SDL_GameControllerGetAxis(pad, which) : 0;
    if (value < -DEADZONE)
        return (value + DEADZONE) * 256 / (32768 - DEADZONE);
    if (value > DEADZONE)
        return (value - DEADZONE) * 256 / (32767 - DEADZONE);
    return 0;
}

static int button(SDL_GameControllerButton which)
{
    return pad && sdl.SDL_GameControllerGetButton(pad, which);
}

enum {
    NAME_PREVIOUS = 1,
    NAME_NEXT = 2,
    NAME_ERASE = 4,
    NAME_ADD = 8,
    NAME_REPEAT_DELAY = 330,
    NAME_REPEAT_INTERVAL = 90
};

static int name_entry_visible(void)
{
    return game->mode == 0 && menu->mode == SCORE_ENTRY_MENU;
}

static int name_direction(unsigned buttons)
{
    return !!(buttons & NAME_NEXT) - !!(buttons & NAME_PREVIOUS);
}

static unsigned current_name_length(void)
{
    return ((unsigned (*)(const void *))GAME_STRING_SIZE)((const void *)&menu->current_entry);
}

static void update_controller_name(int leaving)
{
    if (!name_entry_visible()) {
        name_entry.active = 0;
        return;
    }
    const unsigned buttons =
        button(SDL_CONTROLLER_BUTTON_DPAD_UP) * NAME_NEXT |
        button(SDL_CONTROLLER_BUTTON_DPAD_DOWN) * NAME_PREVIOUS |
        button(SDL_CONTROLLER_BUTTON_DPAD_LEFT) * NAME_ERASE |
        button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) * NAME_ADD;
    const Uint32 now = sdl.SDL_GetTicks();
    if (!name_entry.active) {
        name_entry.active = 1;
        name_entry.character = 0;
        name_entry.buttons = buttons;
        name_entry.repeat_at = now + NAME_REPEAT_DELAY;
        return;
    }
    const unsigned pressed = buttons & ~name_entry.buttons;
    const int direction = name_direction(buttons);
    const int changed = direction != name_direction(name_entry.buttons);
    name_entry.buttons = buttons;
    if (leaving)
        return;

    if (direction && (changed || SDL_TICKS_PASSED(now, name_entry.repeat_at))) {
        const int count = sizeof(name_characters) - 1;
        name_entry.character = (name_entry.character + direction + count) % count;
        name_entry.repeat_at = now + (changed ? NAME_REPEAT_DELAY : NAME_REPEAT_INTERVAL);
    }
    if (pressed & (NAME_ADD | NAME_ERASE)) {
        /* The original string methods keep allocation, length and copy-on-write
           behavior compatible with the game's own keyboard editor and writer. */
        void *entry = (void *)&menu->current_entry;
        const unsigned length = current_name_length();
        if ((pressed & NAME_ADD) && length < SCORE_NAME_CAPACITY)
            ((void *(*)(void *, unsigned, char))GAME_STRING_APPEND)(
                entry, 1, name_characters[name_entry.character]);
        else if ((pressed & NAME_ERASE) && length)
            ((void *(*)(void *, unsigned, unsigned))GAME_STRING_ERASE)(entry, length - 1, 1);
    }
}

void sg_draw_name_entry_help(void)
{
    if (!name_entry_visible())
        return;
    /* This original variadic renderer receives floats in base AAPCS registers. */
    void (*print)(float, float, const char *, ...) = (void (*)(float, float, const char *, ...))GAME_PRINT_TEXT;
    const unsigned length = current_name_length();
    if (length < SCORE_NAME_CAPACITY) {
        /* Each glyph advances 16 pixels in the original logical coordinates. */
        extern void glColor4f(float red, float green, float blue, float alpha);
        const int selected = name_entry.active ? name_entry.character : 0;
        glColor4f(1.0f, 0.75f, 0.25f, 1.0f);
        print(16.0f * length, 192.0f, "%c", name_characters[selected]);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }
    print(0.0f, 240.0f, "D-pad Up/Down: pick");
    print(0.0f, 272.0f, "D-pad Right: add   Left: erase");
    print(0.0f, 304.0f, "Bottom face: save  Right face: cancel");
}

static void setup_controls(void)
{
    open_controller();
}

static void get_input(PandoraController *input)
{
    pump_events();
    open_controller();

    /* Pinedra's virtual pad uses MiSTer's SNES labels. SDL's fallback
       reports Xbox-style positions. Pandora's X is bottom and B is right. */
    const SDL_GameControllerButton face_left =
        pad_uses_mister_layout ? SDL_CONTROLLER_BUTTON_Y : SDL_CONTROLLER_BUTTON_X;
    const SDL_GameControllerButton face_right =
        pad_uses_mister_layout ? SDL_CONTROLLER_BUTTON_A : SDL_CONTROLLER_BUTTON_B;
    const SDL_GameControllerButton face_bottom =
        pad_uses_mister_layout ? SDL_CONTROLLER_BUTTON_B : SDL_CONTROLLER_BUTTON_A;
    const SDL_GameControllerButton face_top =
        pad_uses_mister_layout ? SDL_CONTROLLER_BUTTON_X : SDL_CONTROLLER_BUTTON_Y;

    *input = (PandoraController){
        .left_x = axis(SDL_CONTROLLER_AXIS_LEFTX, keys[SDL_SCANCODE_A], keys[SDL_SCANCODE_D]),
        .left_y = axis(SDL_CONTROLLER_AXIS_LEFTY, keys[SDL_SCANCODE_W], keys[SDL_SCANCODE_S]),
        .right_x = axis(SDL_CONTROLLER_AXIS_RIGHTX, keys[SDL_SCANCODE_J], keys[SDL_SCANCODE_L]),
        .right_y = axis(SDL_CONTROLLER_AXIS_RIGHTY, keys[SDL_SCANCODE_I], keys[SDL_SCANCODE_K]),
        .a = button(face_left),
        .b = button(face_right) ||
             (menu->mode != SCORE_ENTRY_MENU && keys[SDL_SCANCODE_BACKSPACE]),
        .x = button(face_bottom) || keys[SDL_SCANCODE_RETURN],
        .y = button(face_top),
        .up = button(SDL_CONTROLLER_BUTTON_DPAD_UP) || keys[SDL_SCANCODE_UP],
        .down = button(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || keys[SDL_SCANCODE_DOWN],
        .left = button(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || keys[SDL_SCANCODE_LEFT],
        .right = button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || keys[SDL_SCANCODE_RIGHT],
        .l = button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || keys[SDL_SCANCODE_Q],
        .r = button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || keys[SDL_SCANCODE_E],
        .start = button(SDL_CONTROLLER_BUTTON_START) || keys[SDL_SCANCODE_ESCAPE]
    };
    update_controller_name(input->x || input->b);

    if (!smoke.enabled || !smoke.frames)
        return;
    if (game->mode == 0 && sdl.SDL_GetTicks() - smoke.first_frame >= 2500) {
        const int selecting = menu->mode == 6 && menu->selection < smoke.requested_mode;
        input->x = !selecting;
        input->down = selecting;
    }
    if (game->mode == 1) {
        input->left_x = (smoke.play_frames / 45) % 2 ? 140 : -140;
        input->left_y = 75;
        input->right_x = 210;
        input->right_y = -105;
    }
}

static void observe_smoke_frame(void)
{
    const Uint32 now = sdl.SDL_GetTicks();
    if (++smoke.frames == 1) {
        smoke.first_frame = now;
        fprintf(stderr, "sgd: first frame presented, mode=%d\n", game->mode);
    }
    if (game->mode == 0)
        ++smoke.menu_frames;
    if (game->mode == 1 && !game->paused && !game->unpausing) {
        if (++smoke.play_frames == 1) {
            smoke.first_play_frame = now;
            fprintf(stderr, "sgd: live gameplay type %d entered after %u ms at frame %u\n",
                    game->gameplay_mode, now - smoke.first_frame, smoke.frames);
            if (game->gameplay_mode != smoke.requested_mode) {
                fprintf(stderr, "sgd: smoke selected the wrong game type (expected %d)\n",
                        smoke.requested_mode);
                exit(1);
            }
        }
    }
    if (smoke.play_frames >= 60 && now - smoke.first_play_frame >= 5000) {
        fprintf(stderr, "sgd: smoke complete, %u frames, %u menu, %u gameplay, %u ms\n",
                smoke.frames, smoke.menu_frames, smoke.play_frames, now - smoke.first_frame);
        game->quit = 1;
    } else if (now - smoke.first_frame >= 15000) {
        fprintf(stderr, "sgd: smoke timed out, %u frames, %u menu, %u gameplay, mode=%d\n",
                smoke.frames, smoke.menu_frames, smoke.play_frames, game->mode);
        exit(1);
    }
}

static void destroy_platform(void)
{
    close_controller();
    if (context) {
        sdl.SDL_GL_DeleteContext(context);
        context = NULL;
    }
    if (window) {
        sdl.SDL_DestroyWindow(window);
        window = NULL;
    }
    if (video_ready) {
        sdl.SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_VIDEO);
        video_ready = 0;
    }
}

__attribute__((destructor)) static void platform_exit(void)
{
    destroy_platform();
}

static int find_main_game(struct dl_phdr_info *info, size_t size, void *opaque)
{
    (void)size;
    (void)opaque;
    if (info->dlpi_name[0] || info->dlpi_addr)
        return 0;

    int text = 0, data = 0;
    for (int index = 0; index < info->dlpi_phnum; ++index) {
        const ElfW(Phdr) *segment = &info->dlpi_phdr[index];
        if (segment->p_type != PT_LOAD)
            continue;
        const uintptr_t start = segment->p_vaddr;
        const uintptr_t end = start + segment->p_memsz;
        if ((segment->p_flags & PF_X) && start <= 0xea30 && end >= 0xea88)
            text = 1;
        if ((segment->p_flags & PF_W) && start <= GAME_ADDRESS &&
            end >= GAME_ADDRESS + sizeof(PandoraGameState) &&
            end >= MENU_ADDRESS + sizeof(PandoraMenuState))
            data = 1;
    }
    return text && data;
}

__attribute__((constructor)) static void install_controller_hooks(void)
{
    const struct {
        uintptr_t address;
        uint32_t original[2];
        uintptr_t replacement;
    } hooks[] = {
        { 0xea30, { 0xe92d4010, 0xe3a00001 }, (uintptr_t)setup_controls },
        { 0xea70, { 0xeafffda2, 0xe320f000 }, (uintptr_t)close_controller },
        { 0xea80, { 0xe92d4010, 0xe1a04000 }, (uintptr_t)get_input }
    };
    if (!dl_iterate_phdr(find_main_game, NULL)) {
        fprintf(stderr, "sgd: unexpected executable layout\n");
        _exit(1);
    }
    for (unsigned i = 0; i < sizeof(hooks) / sizeof(hooks[0]); ++i) {
        if (memcmp((const void *)hooks[i].address, hooks[i].original, sizeof(hooks[i].original))) {
            fprintf(stderr, "sgd: controller hook at %08lx did not match\n", (unsigned long)hooks[i].address);
            _exit(1);
        }
    }
    const long page_size = sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        fputs("sgd: cannot determine text page size\n", stderr);
        _exit(1);
    }
    const uintptr_t first = hooks[0].address & ~((uintptr_t)page_size - 1);
    const uintptr_t last = (hooks[2].address + 7) & ~((uintptr_t)page_size - 1);
    const size_t length = last - first + page_size;
    if (mprotect((void *)first, length, PROT_READ | PROT_WRITE)) {
        perror("sgd: temporarily writing controller hooks");
        _exit(1);
    }
    for (unsigned i = 0; i < sizeof(hooks) / sizeof(hooks[0]); ++i) {
        uint32_t *entry = (uint32_t *)hooks[i].address;
        entry[0] = 0xe51ff004; /* ldr pc, [pc, #-4] */
        entry[1] = (uint32_t)hooks[i].replacement;
        __builtin___clear_cache((char *)entry, (char *)(entry + 2));
    }
    if (mprotect((void *)first, length, PROT_READ | PROT_EXEC)) {
        perror("sgd: restoring controller text page permissions");
        _exit(1);
    }
    game = (volatile PandoraGameState *)GAME_ADDRESS;
    menu = (volatile PandoraMenuState *)MENU_ADDRESS;
    const char *mode = getenv("SGD_SMOKE");
    smoke.enabled = mode && strcmp(mode, "1") == 0;
    const char *requested = getenv("SGD_SMOKE_MODE");
    if (requested && requested[0] >= '0' && requested[0] <= '3' && requested[1] == '\0')
        smoke.requested_mode = requested[0] - '0';
}

void sg_platform_viewport(int *width, int *height)
{
    *width = OUTPUT_WIDTH;
    *height = OUTPUT_HEIGHT;
    if (window)
        sdl.SDL_GL_GetDrawableSize(window, width, height);
}

PandoraDisplay *sg_XOpenDisplay(const char *name)
{
    (void)name;
    if (!load_sdl())
        return NULL;
    sdl.SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    sdl.SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0", SDL_HINT_OVERRIDE);
    if (sdl.SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "sgd: starting video: %s\n", sdl.SDL_GetError());
        return NULL;
    }
    video_ready = 1;
    if (sdl.SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) < 0)
        fprintf(stderr, "sgd: starting controller: %s\n", sdl.SDL_GetError());
    return &display;
}

int sg_XPending(PandoraDisplay *connection)
{
    (void)connection;
    pump_events();
    return (int)key_count;
}

int sg_XNextEvent(PandoraDisplay *connection, PandoraKeyEvent *event)
{
    (void)connection;
    if (key_count) {
        *event = (PandoraKeyEvent){ .type = key_events[key_head].type, .code = key_events[key_head].code };
        key_head = (key_head + 1) % (sizeof(key_events) / sizeof(key_events[0]));
        --key_count;
    }
    return 0;
}

uint32_t sg_XCreateWindow(PandoraDisplay *connection, uint32_t root, int x, int y,
                          unsigned width, unsigned height, unsigned border, int depth,
                          unsigned window_class, void *visual, unsigned mask, void *attributes)
{
    (void)connection;
    (void)root;
    (void)x;
    (void)y;
    (void)border;
    (void)depth;
    (void)window_class;
    (void)visual;
    (void)mask;
    (void)attributes;
    if (width != GAME_WIDTH || height != GAME_HEIGHT)
        return 0;

    sdl.SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
    sdl.SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 4);
    sdl.SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    sdl.SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    window = sdl.SDL_CreateWindow("Super Geometry Dust", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                 OUTPUT_WIDTH, OUTPUT_HEIGHT, SDL_WINDOW_OPENGL);
    if (!window)
        fprintf(stderr, "sgd: creating window: %s\n", sdl.SDL_GetError());
    return window ? 2 : 0;
}

/* The game uses these X11 operations for fullscreen/window-manager and cursor setup. */
int sg_XChangeProperty(void) { return 1; }
int sg_XChangeWindowAttributes(void) { return 1; }
uint32_t sg_XCreateBitmapFromData(void) { return 1; }
uint32_t sg_XCreatePixmapCursor(void) { return 1; }
int sg_XFreePixmap(void) { return 1; }
uint32_t sg_XInternAtom(void) { return 1; }
int sg_XMapWindow(void) { return 1; }
int sg_XSetWMHints(void) { return 1; }

int sg_XDefineCursor(void)
{
    sdl.SDL_ShowCursor(SDL_DISABLE);
    return 1;
}

int sg_XDestroyWindow(void)
{
    destroy_platform();
    return 1;
}

int sg_XCloseDisplay(void)
{
    destroy_platform();
    return 0;
}

void *sg_eglGetDisplay(PandoraDisplay *connection)
{
    return connection;
}

unsigned sg_eglInitialize(void *connection, int *major, int *minor)
{
    if (!connection || !video_ready) {
        egl_error = EGL_NOT_INITIALIZED_CODE;
        return 0;
    }
    if (major)
        *major = 1;
    if (minor)
        *minor = 4;
    return 1;
}

unsigned sg_eglChooseConfig(void *connection, const int *attributes, void **configs, int capacity, int *count)
{
    (void)attributes;
    if (!connection)
        return 0;
    if (configs && capacity > 0)
        *configs = &config_token;
    if (count)
        *count = 1;
    return 1;
}

void *sg_eglCreateWindowSurface(void *connection, void *config, uint32_t native_window, const int *attributes)
{
    (void)attributes;
    if (!connection || config != &config_token || native_window != 2 || !window) {
        egl_error = EGL_BAD_NATIVE_WINDOW_CODE;
        return NULL;
    }
    return &surface_token;
}

void *sg_eglCreateContext(void *connection, void *config, void *share, const int *attributes)
{
    (void)attributes;
    if (connection && config == &config_token && !share && window)
        context = sdl.SDL_GL_CreateContext(window);
    if (!context) {
        egl_error = EGL_BAD_MATCH_CODE;
        fprintf(stderr, "sgd: opening Pinedra GL context: %s\n", sdl.SDL_GetError());
    }
    return context;
}

unsigned sg_eglMakeCurrent(void *connection, void *draw, void *read, void *requested)
{
    if (!connection || draw != &surface_token || read != draw || !context ||
        context != requested || sdl.SDL_GL_MakeCurrent(window, context) < 0) {
        egl_error = EGL_BAD_MATCH_CODE;
        return 0;
    }
    return 1;
}

unsigned sg_eglSwapInterval(void *connection, int interval)
{
    return connection && context && sdl.SDL_GL_SetSwapInterval(interval) == 0;
}

void sg_wait_for_pinedra_startup(void)
{
    if (!context || startup_synchronized)
        return;

    /* The Pinedra driver queues its startup animation with context creation.
       Like the stock GL renderer's version query, this drains earlier work. */
    enum { GL_VERSION = 0x1f02 };
    extern const unsigned char *glGetString(unsigned name);
    (void)glGetString(GL_VERSION);
    startup_synchronized = 1;
}

unsigned sg_eglSwapBuffers(void *connection, void *surface)
{
    if (!connection || surface != &surface_token || !context)
        return 0;
    sg_wait_for_pinedra_startup();
    sdl.SDL_GL_SwapWindow(window);
    if (smoke.enabled)
        observe_smoke_frame();
    return 1;
}

unsigned sg_eglDestroyContext(void *connection, void *requested)
{
    (void)connection;
    if (context && requested == context) {
        sdl.SDL_GL_DeleteContext(context);
        context = NULL;
        startup_synchronized = 0;
    }
    return 1;
}

unsigned sg_eglDestroySurface(void)
{
    return 1;
}

unsigned sg_eglTerminate(void)
{
    return 1;
}

int sg_eglGetError(void)
{
    const int error = egl_error;
    egl_error = EGL_SUCCESS_CODE;
    return error;
}
