#include "common.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "slus/runtime_saved_state_data.h"

/* Restores saved state when requested; otherwise saves the current state. */
void swap_saved_state_block(void)
{
    if (runtime_state_restore_requested != 0) {
        u32 state_word;
        u8 draw_mode;
        u8 toggle_flags;
        state_word = runtime_saved_state_word;
        draw_mode = runtime_saved_state_byte_04_alias;
        toggle_flags = runtime_saved_state_byte_06;
        runtime_state_restore_requested = 0;
        GAME_STATE->options.option_color = state_word;
        GAME_STATE->options.draw_mode = draw_mode;
        GAME_STATE->options.toggle_flags = toggle_flags;
    } else {
        u32 state_word;
        u8 draw_mode;
        u8 toggle_flags;
        state_word = GAME_STATE->options.option_color;
        draw_mode = GAME_STATE->options.draw_mode;
        toggle_flags = GAME_STATE->options.toggle_flags;
        runtime_saved_state_word = state_word;
        runtime_saved_state_byte_04_alias = draw_mode;
        runtime_saved_state_byte_06 = toggle_flags;
    }
}
