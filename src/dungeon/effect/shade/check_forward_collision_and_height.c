#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/effect/shade.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Checks whether the position ahead passes the collision and height tests. */
s16 check_forward_collision_and_height(ObjectPosition *position, ActorRecord *actor) {
    s16 surface_height;
    s32 probe_y;
    s32 probe_x;
    s16 probe_height;
    s32 height;
    ActorDirectionStep *offset_table;
    ActorDirectionStep *offset;

    height = position->z.w.i;
    probe_height = height - 0x20;
    offset_table = actor_direction_step_pairs;
    offset = &offset_table[FACING_DIRECTION(actor->facing)];
    probe_x = (position->x.w.i + (offset->x << TILE_SHIFT)) & 0xFFFF;
    probe_y = (position->y.w.i + (offset->y << TILE_SHIFT)) & 0xFFFF;
    if (check_left_tile_and_center_height(probe_x, probe_y, probe_height) == 0) {
        surface_height = sample_terrain_surface_height(probe_x, probe_y, probe_height);
        if (!(surface_height < TERRAIN_NO_FLOOR &&
              (position->z.w.i - 0x40) < surface_height)) {
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}
