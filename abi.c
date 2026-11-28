#define _GNU_SOURCE
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The original game's FP arguments and results use core registers.
 * Inside each wrapper GCC calls the native runtime with the VFP ABI. */
#define GAME_ABI __attribute__((pcs("aapcs")))

GAME_ABI float sg_atan2f(float y, float x) { return atan2f(y, x); }
GAME_ABI float sg_cosf(float x) { return cosf(x); }
GAME_ABI double sg_pow(double x, double y) { return pow(x, y); }
GAME_ABI float sg_powf(float x, float y) { return powf(x, y); }
GAME_ABI double sg_sin(double x) { return sin(x); }
GAME_ABI void sg_sincosf(float x, float *s, float *c) { sincosf(x, s, c); }
GAME_ABI float sg_sinf(float x) { return sinf(x); }

GAME_ABI float sg___strtof_l(const char *s, char **end, locale_t loc)
{
    return strtof_l(s, end, loc);
}

GAME_ABI double sg___strtod_l(const char *s, char **end, locale_t loc)
{
    return strtod_l(s, end, loc);
}

GAME_ABI long double sg_strtold_l(const char *s, char **end, locale_t loc)
{
    return strtold_l(s, end, loc);
}

typedef struct _Mix_Music Mix_Music;
extern const char *SDL_GetError(void);
extern int Mix_OpenAudio(int, unsigned short, int, int);
extern Mix_Music *Mix_LoadMUS(const char *);
extern int Mix_PlayMusic(Mix_Music *, int);
extern void sg_wait_for_pinedra_startup(void);

int sg_Mix_OpenAudio(int frequency, unsigned short format, int channels, int chunk_size)
{
    int result = Mix_OpenAudio(frequency, format, channels, chunk_size);
    if (result < 0)
        fprintf(stderr, "SGD audio open failed: %s\n", SDL_GetError());
    else
        fprintf(stderr, "SGD audio open: %d Hz, %d channels\n", frequency, channels);
    return result;
}

Mix_Music *sg_Mix_LoadMUS(const char *path)
{
    char pcm_path[256];
    const size_t length = strlen(path);
    const char *playback_path = path;
    if (length >= 4 && length <= sizeof(pcm_path) - sizeof(".wav") &&
        strcmp(path + length - 4, ".mp3") == 0) {
        memcpy(pcm_path, path, length);
        memcpy(pcm_path + length, ".wav", sizeof(".wav"));
        playback_path = pcm_path;
    }
    Mix_Music *music = Mix_LoadMUS(playback_path);
    fprintf(stderr, "SGD music load %s: %s\n", path, music ? "OK" : SDL_GetError());
    return music;
}

int sg_Mix_PlayMusic(Mix_Music *music, int loops)
{
    sg_wait_for_pinedra_startup();
    int result = Mix_PlayMusic(music, loops);
    fprintf(stderr, "SGD music playback: %s\n", result == 0 ? "OK" : SDL_GetError());
    return result;
}
