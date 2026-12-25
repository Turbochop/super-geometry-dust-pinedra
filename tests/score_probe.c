/* ARM test only. Run via LD_PRELOAD with a separate copy of the game in
 * an EMPTY temporary directory. Menu::Menu writes its files before main. */
#include "../scores.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static PandoraMenuState *const menu = (void *)0xe1364;
static void (*const change)(void *, int) = (void *)0x20ef0;
static void (*const add)(void *, int, int) = (void *)0x240d0;
static void __attribute__((pcs("aapcs"))) (*const poll_menu)(void *, double) = (void *)0x24c90;
static const char *const files[4] = {
    "highScores.txt", "highScores_meteor.txt", "highScores_survival.txt", "highScores_scavenger.txt"
};
static int cues, halts;
static uint8_t controller[28];
static int32_t keyboard[256];
static uint32_t now;
typedef char Tables[4][512];

int Mix_PlayChannelTimed(int channel, void *sample, int loops, int ms)
{
    (void)channel; (void)sample; (void)loops; (void)ms;
    return 0;
}
int Mix_HaltMusic(void) { ++halts; return 0; }
int Mix_PlayMusic(void *music, int loops)
{
    assert(music == *(void **)0xfc3f8 && loops == -1);
    ++cues;
    return 0;
}

static void step(unsigned action)
{
    now += 250;
    memset(controller, 0, sizeof(controller));
    if (!sg_score_input(menu, action, now)) {
        controller[17] = !!(action & SCORE_BACK);
        controller[18] = !!(action & SCORE_ACCEPT);
    }
    poll_menu(menu, .25);
}
static void tap(unsigned action) { step(action); step(0); }

static void read_tables(Tables out)
{
    memset(out, 0, sizeof(Tables));
    for (int i = 0; i < 4; ++i) {
        FILE *f = fopen(files[i], "r");
        assert(f && fread(out[i], 1, 512, f) > 0);
        assert(feof(f));
        fclose(f);
    }
}

static void verify(Tables expected)
{
    Tables disk;
    read_tables(disk);
    assert(!memcmp(expected, disk, sizeof(Tables)));
    for (int i = 0; i < 4; ++i) {
        ScoreTable *t = &menu->tables[i];
        char ram[512] = "";
        for (int j = 0; j < 10; ++j) {
            assert(!strncmp(t->labels[j], t->names[j], strlen(t->names[j])));
            snprintf(ram + strlen(ram), sizeof(ram) - strlen(ram), "%s\t%d\n",
                     t->names[j], t->scores[j]);
        }
        assert(!strcmp(ram, disk[i]));
    }
}

void *sg_XOpenDisplay(const char *unused)
{
    (void)unused;
    char cwd[256];
    assert(getcwd(cwd, sizeof(cwd)) && !strncmp(cwd, "/tmp/sgd-scores-", 16));
    ((void (*)(void *, void *))0x22a20)(menu, controller);
    ((void (*)(void *, void *))0x22a40)(menu, keyboard);
    change(menu, 0);
    step(0);
    Tables defaults, saved;
    read_tables(defaults);
    verify(defaults);
    for (int mode = 0; mode < 4; ++mode) {
        for (int rank = 0; rank < 10; ++rank) {
            int before = cues;
            add(menu, menu->tables[mode].scores[rank] + 1, mode);
            assert(menu->mode == SCORE_ENTRY_MENU && !*menu->current_entry);
            step(0);
            if (rank != 0) {
                tap(SCORE_UP);
                tap(SCORE_RIGHT);
                assert(!strcmp(menu->current_entry, "b"));
            }
            step(SCORE_BACK); step(SCORE_BACK); step(0);
            step(SCORE_RIGHT); step(0);
            step(SCORE_ACCEPT); step(SCORE_ACCEPT); step(0);
            assert(menu->mode == SCORE_ENTRY_MENU && cues == before);
            assert(!strcmp(menu->current_entry, rank ? "b" : ""));
            tap(SCORE_RIGHT);
            assert(!strcmp(menu->current_entry, rank ? "bb" : "a"));
            tap(SCORE_BACK); tap(SCORE_LEFT); tap(SCORE_BACK);
            assert(menu->mode == SCORE_ENTRY_MENU && cues == before);
            tap(SCORE_BACK); tap(SCORE_ACCEPT);  /* Default No again. */
            assert(menu->mode == SCORE_ENTRY_MENU && cues == before);
            tap(SCORE_BACK); tap(SCORE_LEFT);
            step(SCORE_ACCEPT); step(SCORE_ACCEPT); step(0);
            assert(menu->mode == MODE_SELECT && !*menu->current_entry);
            assert(cues == before + 1 && halts == cues);
            verify(defaults);
        }
    }
    puts("PASS 40 ranked cancellations, No, B, holds, name clearing and menu music calls");
    for (int i = 0; i < 4; ++i) {
        add(menu, 12345678 + i, i);
        step(0);
        for (int j = 0; j < 14; ++j) tap(SCORE_RIGHT);
        assert(strlen(menu->current_entry) == 13);
        tap(SCORE_LEFT);
        assert(strlen(menu->current_entry) == 12);
        tap(SCORE_ACCEPT);
        assert(menu->mode == SCORE_LIST && menu->tables[i].scores[0] == 12345678 + i);
        assert(!strcmp(menu->tables[i].names[0], "aaaaaaaaaaaa"));
    }
    read_tables(saved);
    verify(saved);
    for (int i = 0; i < 4; ++i) {
        assert(strcmp(defaults[i], saved[i]));
        assert(!strncmp(defaults[i], strchr(saved[i], '\n') + 1, strlen(strchr(saved[i], '\n') + 1)));
    }
    puts("PASS original save, 13-letter cap, erase and cross-mode writes after cancel");
    for (int i = 0; i < 4; ++i) {
        menu->category = i;
        tap(SCORE_RESET_MODE); tap(SCORE_ACCEPT);
        tap(SCORE_RESET_ALL); tap(SCORE_UP); tap(SCORE_BACK);
        tap(SCORE_RESET_ALL); tap(SCORE_ACCEPT);
        assert(menu->mode == SCORE_LIST);
        verify(saved);

        tap(SCORE_RESET_MODE); tap(SCORE_LEFT); tap(SCORE_ACCEPT);
        memcpy(saved[i], defaults[i], sizeof(saved[i]));
        verify(saved);
    }
    tap(SCORE_RESET_ALL); tap(SCORE_UP); tap(SCORE_ACCEPT);
    verify(defaults);
    for (int i = 0; i < 4; ++i) {
        add(menu, 19999999, i); step(0); tap(SCORE_RIGHT); tap(SCORE_ACCEPT);
    }
    tap(SCORE_RESET_ALL); tap(SCORE_LEFT); tap(SCORE_ACCEPT);
    verify(defaults);
    add(menu, 7777777, 0); step(0); tap(SCORE_BACK); tap(SCORE_UP); tap(SCORE_ACCEPT);
    verify(defaults);
    puts("PASS reset current, reset all, decline, label refresh, cancel after reset");
    fflush(stdout);
    _Exit(0);
}
