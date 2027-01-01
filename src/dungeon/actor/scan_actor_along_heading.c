#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/item/actor_target.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "sdk/libc.h"
#include "shared/direction.h"

/* Stop at the first eligible actor within height reach and save its tile. A blocked step or map edge
 * returns NULL with negated coordinates. If the scan steps past the last tile, it saves the next tile
 * but returns the last lookup, even if the actor was outside height reach. */
ActorRecord *scan_actor_along_heading(ActorRecord *actor, s32 start_x, s32 start_y, s16 heading, s16 max_steps) {
    s32 dir;
    u16 x;
    u16 y;
    s16 height;
    ActorRecord *found;
    s32 i;

    found = NULL;
    dir = heading = FACING_DIRECTION(heading);
    height = HEIGHT_STEP;
    x = dir_step_x[dir] + start_x;
    y = dir_step_y[dir] + start_y;
    if (is_map_coordinate_out_of_bounds(x, y) != 0) {
        actor->creature.target_tile_x = dir_step_x[dir] - x;
        actor->creature.target_tile_y = dir_step_y[dir] - y;
        return NULL;
    }
    for (i = 0; i < max_steps; i++) {
        found = find_eligible_entry_at_coordinates(actor, x, y);
        if (found != NULL && abs(found->creature.ground_height - actor->creature.ground_height) <= height) {
            break;
        }
        if (is_map_coordinate_out_of_bounds(x + dir_step_x[dir], y + dir_step_y[dir]) != 0) {
            actor->creature.target_tile_x = dir_step_x[dir] - x;
            actor->creature.target_tile_y = dir_step_y[dir] - y;
            return NULL;
        }
        if (is_next_tile_blocked_or_without_floor(tile_origin((s16)x), tile_origin((s16)y),
                                                  actor->creature.ground_height - height,
                                                  heading << DIRECTION_SHIFT) != 0) {
            actor->creature.target_tile_x = -x;
            actor->creature.target_tile_y = -y;
            return NULL;
        }
        height += HEIGHT_STEP;
        x += dir_step_x[dir];
        y += dir_step_y[dir];
    }
    actor->creature.target_tile_x = x;
    actor->creature.target_tile_y = y;
    return found;
}
