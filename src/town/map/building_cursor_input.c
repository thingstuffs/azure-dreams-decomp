#include "shared/sprite_frame_state.h"
/* Map cursor input. */
#include "town/map/building_cursor_input.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "shared/pad_state.h"
#include "slus.h"
#include "dungeon/level/movement_limits.h"

#define MAP_CURSOR_SECONDARY_COUNT 33
#define MAP_CURSOR_BUILDING_COUNT 67

/* Store the selected building and request SCENE_PLACE at the centre of the tile one past the stored one in X and in
 * Y. */
void select_building_and_request_scene(s32 building_index) {
    town_map_selection_state[MAP_SELECTION_BUILDING] = building_index;
    request_scene_state_with_parameters(
        SCENE_PLACE, ((town_map_selection_state[MAP_SELECTION_X] + 1) << TILE_SHIFT) | MAP_TILE_MIDPOINT,
        ((town_map_selection_state[MAP_SELECTION_Y] + 1) << TILE_SHIFT) | MAP_TILE_MIDPOINT, -256,
        runtime_dispatch_state.entry_flags);
}

/* Updates two wrapping indices from input flags and calls select_building_and_request_scene on a button combination. */
void update_map_cursor_from_input(void) {
    GameWork *input_state = &g_game_work;
    u32 input_flags = input_state->controller.pressed;
    const u32 left_button = PAD_LEFT;
    u32 building_index_or_buttons;
    s32 masked_buttons;

    if (input_flags & PAD_SECOND(left_button)) {
        town_map_cursor_secondary_index += MAP_CURSOR_SECONDARY_COUNT - 1;
    }
    if (input_flags & PAD_SECOND(PAD_RIGHT)) {
        town_map_cursor_secondary_index++;
    }
    town_map_cursor_secondary_index %= MAP_CURSOR_SECONDARY_COUNT;
    if (input_flags & PAD_SECOND(PAD_DOWN)) {
        town_map_cursor_building_index += MAP_CURSOR_BUILDING_COUNT - 1;
    }
    if (input_flags & PAD_SECOND(PAD_UP)) {
        town_map_cursor_building_index++;
    }
    building_index_or_buttons = town_map_cursor_building_index;
    building_index_or_buttons -= (building_index_or_buttons / MAP_CURSOR_BUILDING_COUNT) * MAP_CURSOR_BUILDING_COUNT;
    town_map_cursor_building_index = building_index_or_buttons;
    building_index_or_buttons = input_state->controller.held;
    masked_buttons = building_index_or_buttons & PAD_SECOND(PAD_TRIANGLE | PAD_CROSS);
    if (masked_buttons == PAD_SECOND(PAD_TRIANGLE | PAD_CROSS)) {
        select_building_and_request_scene(town_map_cursor_building_index);
    }
}
