#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Update movement toward the target tile and finalize position and height when the timer expires. */
s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 current_y;
    s32 x_step;
    s16 ticks_left;
    s16 target_height;

    ticks_left = body->action_timer;
    if (ticks_left != 0) {
        x_step = (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / ticks_left;
        current_y = motion->y.w.i;
        motion->velocity_x.v = x_step;
        motion->velocity_y.v = (distance_to_tile_center(sprite->tile_y, current_y) << 16) / body->action_timer;
    }
    body->action_timer--;
    if (body->action_timer <= 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        target_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
            tile_center(sprite->tile_y),
            actor->creature.ground_height - HEIGHT_STEP);
        if (target_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high = body->height_offset.parts.high + (actor->creature.ground_height - target_height);
            actor->creature.ground_height = target_height;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return 1;
    }
    return 0;
}
