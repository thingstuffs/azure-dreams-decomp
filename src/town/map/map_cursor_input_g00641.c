#include "shared/sprite_frame_state.h"
/* Map cursor input. */
#include "town/map/map_cursor_input_g00641.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "shared/pad_state.h"
#include "slus.h"

/* Store the state byte and invoke the handler at the stored tile center. */
void select_building_and_request_scene(s32 building_index)
{
    town_map_selection_state[6] = building_index;
    request_scene_state_with_parameters(SCENE_PLACE, ((town_map_selection_state[0] + 1) << 6) | 0x20,
                  ((town_map_selection_state[1] + 1) << 6) | 0x20, -0x100,
                  runtime_dispatch_state.entry_flags);
}

/* Updates two wrapping indices from input flags and calls select_building_and_request_scene on a button combination. */
void update_map_cursor_from_input(void) {
    GameWork *input_state = &g_game_work;
    s32 input_flags = input_state->pressed_buttons;
    u32 buttons;
    s32 masked_buttons;

    if (input_flags < 0) {
        town_map_cursor_secondary_index += 0x20;
    }
    if (input_flags & PAD_SECOND(PAD_RIGHT)) {
        town_map_cursor_secondary_index++;
    }
    town_map_cursor_secondary_index %= 33;
    if (input_flags & PAD_SECOND(PAD_DOWN)) {
        town_map_cursor_building_index += 0x42;
    }
    if (input_flags & PAD_SECOND(PAD_UP)) {
        town_map_cursor_building_index++;
    }
    buttons = town_map_cursor_building_index;
    buttons -= buttons / 67 * 67;
    town_map_cursor_building_index = buttons;
    buttons = input_state->buttons;
    masked_buttons = buttons & PAD_SECOND(PAD_TRIANGLE | PAD_CROSS);
    if (masked_buttons == 0x500000) {
        select_building_and_request_scene(town_map_cursor_building_index);
    }
}
