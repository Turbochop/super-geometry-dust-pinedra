/* MiSTer ARM regression test. Run with LD_PRELOAD on a separate copy
 * in a new /tmp/sgd-scores-XXXXXXXX folder, just like score_probe.c. */
#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static uint8_t *const game = (void *)0xc50d8;
static uint8_t *const controller = (void *)0xe1348;
static void (*const read_pad)(void *) = (void *)0xea80;
static void (*const set_pad)(void *, void *) = (void *)0x19bb0;
static void (*const movement)(void *, int) = (void *)0x1caa0;
static void (*const firing)(void *, int) = (void *)0x1cab0;
static void (*const poll)(void *) = (void *)0x1d0e0;
static int buttons, stick, shots, shot_x, shot_y;
static const char *pad_name;

/* Feed both controller paths without opening any real devices or windows. */
static int init(Uint32 flags) { (void)flags; return 0; }
static int count(void) { return 1; }
static const char *name(int i) { (void)i; return pad_name; }
static SDL_bool is_pad(int i) { return i == 0 ? SDL_TRUE : SDL_FALSE; }
static SDL_GameController *open_pad(int i) { (void)i; return (void *)controller; }
static SDL_bool attached(SDL_GameController *pad) { (void)pad; return SDL_TRUE; }
static int event(SDL_Event *e) { (void)e; return 0; }
static Uint8 button(SDL_GameController *pad, SDL_GameControllerButton id)
{
    (void)pad;
    return !!(buttons & (1 << id));
}
static Sint16 axis(SDL_GameController *pad, SDL_GameControllerAxis id)
{
    (void)pad;
    return id == SDL_CONTROLLER_AXIS_RIGHTX && stick ? 32767 : 0;
}
typedef void *(*Lookup)(void *, const char *);
void *dlsym(void *h, const char *s)
{
    if (!strcmp(s, "SDL_InitSubSystem")) return init;
    if (!strcmp(s, "SDL_NumJoysticks")) return count;
    if (!strcmp(s, "SDL_JoystickNameForIndex")) return name;
    if (!strcmp(s, "SDL_IsGameController")) return is_pad;
    if (!strcmp(s, "SDL_GameControllerOpen")) return open_pad;
    if (!strcmp(s, "SDL_GameControllerGetAttached")) return attached;
    if (!strcmp(s, "SDL_GameControllerGetButton")) return button;
    if (!strcmp(s, "SDL_GameControllerGetAxis")) return axis;
    if (!strcmp(s, "SDL_PollEvent")) return event;
    Lookup lookup = dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.4");
    return lookup(h, s);
}

/* Observe the native Game::pollInput result just before the game creates
 * a shot. Only this disposable process's private code page is touched. */
static void capture(void *self, int x, int y)
{
    assert(self == game);
    ++shots;
    shot_x = x;
    shot_y = y;
}
static void capture_shots(void)
{
    uint32_t *entry = (void *)0x1caf0;
    assert(entry[0] == 0xe30cc1b8 && entry[1] == 0xe340c001);
    const long size = sysconf(_SC_PAGESIZE);
    assert(size > 0);
    void *page = (void *)((uintptr_t)entry & ~((uintptr_t)size - 1));
    assert(!mprotect(page, size, PROT_READ | PROT_WRITE));
    entry[0] = 0xe51ff004;  /* ldr pc, [pc, #-4] */
    entry[1] = (uintptr_t)capture;
    __builtin___clear_cache((char *)entry, (char *)(entry + 2));
    assert(!mprotect(page, size, PROT_READ | PROT_EXEC));
}

static void sample(int mask)
{
    buttons = mask;
    shots = shot_x = shot_y = 0;
    read_pad(controller);
    poll(game);
}
void *sg_XOpenDisplay(const char *unused)
{
    (void)unused;
    char cwd[256];
    assert(getcwd(cwd, sizeof(cwd)) && !strncmp(cwd, "/tmp/sgd-scores-", 16));
    pad_name = getenv("VIRTUAL_PAD") ? "MiSTer gamepad" : "Xbox";
    Lookup lookup = dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.4");
    void *shim = dlopen("libsgd-pinedra.so", RTLD_NOW | RTLD_NOLOAD);
    assert(shim);
    void *(*start)(const char *) = lookup(shim, "sg_XOpenDisplay");
    assert(start && start(NULL));
    set_pad(game, controller);
    *(int *)(game + 44) = 1;
    capture_shots();

    enum { A = 1 << SDL_CONTROLLER_BUTTON_A, B = 1 << SDL_CONTROLLER_BUTTON_B,
           X = 1 << SDL_CONTROLLER_BUTTON_X, Y = 1 << SDL_CONTROLLER_BUTTON_Y };
    const struct { const char *label; int mask, x, y; } cases[] = {
        {"A", A, 0, 256}, {"B", B, 256, 0}, {"X", X, -256, 0}, {"Y", Y, 0, -256},
        {"AB", A|B, 181, 181}, {"BY", B|Y, 181, -181},
        {"YX", Y|X, -181, -181}, {"XA", X|A, -181, 181}
    };
    int failures = 0;
    movement(game, 0);
    for (int option = 1; option <= 3; option += 2) {
        firing(game, option);
        printf("%s firing=%d", pad_name, option);
        for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            sample(cases[i].mask);
            printf(" %s(%d,%d)", cases[i].label, shot_x, shot_y);
            if (shots != 1 || shot_x != cases[i].x || shot_y != cases[i].y)
                ++failures;
            sample(0);
            assert(!shots);
        }
        puts("");
    }
    firing(game, 1);
    stick = 1;
    sample(X);
    assert(shots == 1 && shot_x == 256 && shot_y == 0);
    stick = 0;
    movement(game, 3);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        sample(cases[i].mask);
        assert(!shots);
        float dir[2];
        memcpy(dir, game + 48, sizeof(dir));
        if (dir[0] != cases[i].x || dir[1] != cases[i].y)
            ++failures;
    }
    printf("%s %s, firing, release, stick priority and face movement, %d mismatches\n",
           failures ? "FAIL" : "PASS", pad_name, failures);
    fflush(stdout);
    _Exit(failures ? 1 : 0);
}
