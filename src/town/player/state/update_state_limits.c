#include "slus/map_state.h"
#include "common.h"
#include "slus/town_map_selection_data.h"
#include "town/data.h"

#include "shared/entity.h"
#include "town/player/state.h"

/* Adjust the inner X edges of the third and fourth blocking rectangles outside SCENE_PLACE. */
void adjust_blocking_rect_x_edges_by_y(ObjectPosition *position) {
    s32 input_value;

    if (map_runtime_state.scene_selector == SCENE_PLACE) {
        return;
    }

    input_value = position->y.v;
    if (input_value <= 0x03FFFFFF) {
        player_blocking_rects[9] = 0x0F500000;
        player_blocking_rects[12] = 0x10B00000;
    } else {
        player_blocking_rects[9] = 0x13500000 - input_value;
        player_blocking_rects[12] = position->y.v + 0x0CB00000;
    }
}
