#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/player.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"
#include "dungeon/actor/state_ids.h"

/* Updates a spinning movement sequence and restores the actor's original rotation. */
void update_player_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_RANDOM_WARP_BEGIN:
        actor->movement_facing = actor->facing & ANGLE_MASK;
        actor->flags1C &= ~ACTOR_UNAVAILABLE;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_RANDOM_WARP_RISE:
        actor->facing += ANGLE_STEP;
        position->velocity_z.v += WORLD_UNITS(-1);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        actor->ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            (view_outline_snap_pending = 1, -0x400));
        body->height_offset.parts.high = -0x200;
        body->action_timer = 0x10;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;
    case ACTOR_RANDOM_WARP_FALL:
        actor->facing += ANGLE_STEP;
        if (body->action_work.player.input_flags & PLAYER_ON_GROUND) {
            body->action_timer = 0x20;
            body->action_phase++;
        }
        return;
    case ACTOR_RANDOM_WARP_TURN_BACK:
        actor->facing += ANGLE_STEP;
        if ((actor->facing & ANGLE_MASK) != (actor->movement_facing & ANGLE_MASK)) {
            return;
        }
        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->facing = actor->movement_facing;
        actor->flags1C &=
            ~ACTOR_UNAVAILABLE;
        restore_player_control_callback(body, actor);

        return;
    default:
        return;
    }
}
