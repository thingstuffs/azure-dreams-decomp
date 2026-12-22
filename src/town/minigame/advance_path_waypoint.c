#include "common.h"
#include "town/minigame/entry_state.h"
#include "town/minigame.h"
#include "shared/entity.h"
#include "shared/minigame_body.h"

/* Advance the entry index when the point is inside its bounds, counting completed cycles. */
void advance_path_waypoint(ObjectPosition *position, MinigameProgressPair16 *progress) {
    s16 entry_y;
    s16 entry_x;
    s16 point_x;
    s32 point_y;
    WaypointBounds *entry;

    point_x = position->x.w.i;
    point_y = position->y.w.i;
    entry = minigame_path_waypoints;
    entry += progress->checkpoint_index;
    entry_x = entry->x;
    if ((point_x >= entry_x) &&
        ((entry_x + entry->width) >= point_x)) {
        entry_y = entry->y;
        if (point_y >= entry_y && (entry_y + entry->height) >= point_y) {
            progress->checkpoint_index++;
            if ((s16)progress->checkpoint_index >= 0xE) {
                progress->checkpoint_index = 0;
                progress->lap_count++;
            }
        }
    }
}
