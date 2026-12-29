#include "common.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "slus/data.h"
#include "slus/runtime_saved_state_data.h"

/* Save the option color, draw mode and toggle flags, or restore those three fields and clear the restore request. */
void save_or_restore_game_options(void)
{
    if (runtime_state_restore_requested != 0) {
        u32 option_color;
        u8 draw_mode;
        u8 toggle_flags;
        option_color = saved_option_color;
        draw_mode = saved_option_draw_mode;
        toggle_flags = saved_option_toggle_flags;
        runtime_state_restore_requested = 0;
        GAME_STATE->options.option_color = option_color;
        GAME_STATE->options.draw_mode = draw_mode;
        GAME_STATE->options.toggle_flags = toggle_flags;
    } else {
        u32 option_color;
        u8 draw_mode;
        u8 toggle_flags;
        option_color = GAME_STATE->options.option_color;
        draw_mode = GAME_STATE->options.draw_mode;
        toggle_flags = GAME_STATE->options.toggle_flags;
        saved_option_color = option_color;
        saved_option_draw_mode = draw_mode;
        saved_option_toggle_flags = toggle_flags;
    }
}
