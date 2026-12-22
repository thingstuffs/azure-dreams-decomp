#include "common.h"
#include "dungeon/player/input.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"


/* Check for flags in mask 0xF0A3 while flag 0x10 is clear. */
s16 has_action_input_without_modifier(void) {
    if (!(g_game_work.buttons & PAD_TRIANGLE)) {
        if (g_game_work.buttons & (PAD_DIRECTIONS | PAD_SQUARE | PAD_CIRCLE | PAD_R2 | PAD_L2)) {
            return 1;
        }
    }
    return 0;
}
