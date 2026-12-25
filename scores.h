#pragma once

#include <stddef.h>
#include <stdint.h>

enum { SCORE_LIST = 2, SCORE_ENTRY_MENU = 4, MODE_SELECT = 6, MODES = 4, ROWS = 10 };

/* The Pandora game stores numbers, names and dotted labels in separate
 * vectors. Each string element is a one-word C++ string, owned by the game. */
typedef struct {
    int32_t *scores, *end, *capacity;
    char **names, **names_end, **names_capacity;
    char **labels, **labels_end, **labels_capacity;
} ScoreTable;

typedef struct {
    unsigned char unused[12];
    int32_t *keyboard;
    unsigned char menu_data[0x110 - 16];
    int32_t selection, mode, category;
    unsigned char options[0x140 - 0x11c];
    ScoreTable tables[MODES];
    char *current_entry;
} PandoraMenuState;

_Static_assert(offsetof(PandoraMenuState, mode) == 0x114, "Pandora menu ABI");
_Static_assert(offsetof(PandoraMenuState, tables) == 0x140 && sizeof(ScoreTable) == 36, "Pandora tables ABI");
_Static_assert(offsetof(PandoraMenuState, current_entry) == 0x1d0, "Pandora name editor ABI");

enum {
    SCORE_UP = 1, SCORE_DOWN = 2, SCORE_LEFT = 4, SCORE_RIGHT = 8,
    SCORE_ACCEPT = 16, SCORE_BACK = 32, SCORE_RESET_MODE = 64, SCORE_RESET_ALL = 128
};

/* A nonzero return consumes this frame's input, including the native editor. */
int sg_score_input(volatile PandoraMenuState *menu, unsigned buttons, uint32_t now);
void sg_score_draw(volatile PandoraMenuState *menu);
void sg_score_pointer(float center_x, float top);
void sg_button_disc(float center_x, float center_y);
