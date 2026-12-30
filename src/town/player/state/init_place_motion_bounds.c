#include "common.h"
#include "slus/map_state.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/data.h"

/* Build player movement bounds from the null-terminated list of inset rectangles. Set a blocking rectangle on maps 8
 * and 11 and an empty list elsewhere. */
void init_place_motion_bounds(struct TownRectangle **entries) {
    s16 map_index;

    player_motion_bounds[PLAYER_RECT_MIN_X] = 0x1FFFFFFF;
    player_motion_bounds[PLAYER_RECT_MIN_Y] = 0x1FFFFFFF;
    player_motion_bounds[PLAYER_RECT_MAX_X] = 0;
    player_motion_bounds[PLAYER_RECT_MAX_Y] = 0;
    for (; *entries != NULL; entries++) {
        expand_bounds_to_inset_rectangle(player_motion_bounds, *entries);
    }
    map_index = map_runtime_state.map_index;
    if (map_index == 8) {
        player_blocking_rects[PLAYER_RECT_MIN_X] = 0x03000000;
        player_blocking_rects[PLAYER_RECT_MAX_X] = 0x04000000;
        player_blocking_rects[PLAYER_RECT_MAX_Y] = 0x02A00000;
        player_blocking_rects[PLAYER_RECT_MIN_Y] = 0;
        player_blocking_rects[PLAYER_RECT_WORDS] = PLAYER_RECTS_END;
        return;
    }
    if (map_index == 0xB) {
        player_blocking_rects[PLAYER_RECT_MIN_X] = 0;
        player_blocking_rects[PLAYER_RECT_MAX_X] = 0x04A00000;
        player_blocking_rects[PLAYER_RECT_MAX_Y] = 0x03B00000;
        player_blocking_rects[PLAYER_RECT_MIN_Y] = 0;
        player_blocking_rects[PLAYER_RECT_WORDS] = PLAYER_RECTS_END;
        return;
    }
    player_blocking_rects[PLAYER_RECT_MIN_X] = PLAYER_RECTS_END;
}
