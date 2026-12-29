#include "common.h"
#include "dungeon/player/input.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"


/* Return 1 if a direction, Square, Circle, R2 or L2 is held while Triangle is not, else 0. */
s16 has_action_input_without_modifier(void) {
    if (!(g_game_work.controller.held & PAD_TRIANGLE)) {
        if (g_game_work.controller.held & (PAD_DIRECTIONS | PAD_SQUARE | PAD_CIRCLE | PAD_R2 | PAD_L2)) {
            return 1;
        }
    }
    return 0;
}
