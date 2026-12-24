#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/killer.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"


/* Updates directional movement, then stops or returns the entity to its grid position. */
void update_directional_grid_movement(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 current_x;
    s32 current_y;
    s32 target_x;
    s32 tracked_addr;
    s32 table_index;
    short *y_table;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 15;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 15;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, killer_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        body->action_timer = timer;
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v +=
            dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 14;

        table_index = FACING_DIRECTION(actor->movement_facing);
        y_table = dir_step_y;
        motion->velocity_y.v +=
            y_table[table_index] << 14;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, killer_defeat_direction_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer != 0) {
            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_x.v =
                ((target_x - current_x) << 15) /
                body->action_timer;
            motion->velocity_y.v =
                ((tile_origin(sprite->tile_y) - current_y) << 15) /
                body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_addr = (s32)g_dungeon_status.pending_display_owner;
        if (tracked_addr == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = tracked_addr & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_killer_behavior;
        return;

    default:
        return;
    }
}
