#include "shared/actor_status_flags.h"
#include "dungeon/player/object.h"

struct SpriteFrameState;

struct ObjectPosition;
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"




/* Three-stage knockback script driven by the 0x9B step byte: stage 0 seeds the velocity from the facing table and picks the timer, stage 1 decays that velocity a quarter per frame, stage 2 steers back to the tile centre and ends by clearing the motion record. */
void update_actor_knockback(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    s32 value;
    s32 random;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        spawn_manoeva_particle_burst(motion, sprite);
        apply_clamped_actor_value_delta(actor);
        motion->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->movement_facing)] << 15;
        motion->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->movement_facing)] << 15;
        body->action_phase++;

        if (actor->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, manoeva_frame_set);
            return;
        }
        random = generate_random_value() & 3;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            if (random == 0) {
                create_knockback_travel_object(body, motion, sprite, actor);
            }
            body->tail.scratch.manoeva.timer = -1;
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        timer = -1;
        if (actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        }
        body->action_timer = timer;
        if (random != 0) {
            body->tail.scratch.manoeva.timer = -1;
        } else {
            body->tail.scratch.manoeva.timer = 1;
        }
                        /* fall through */
    case ACTOR_RECOIL_SLIDE:
        motion->velocity_x.v -= motion->velocity_x.v / 4;
        motion->velocity_y.v -= motion->velocity_y.v / 4;

        body->tail.scratch.manoeva.timer--;
        if (body->tail.scratch.manoeva.timer == 0) {
            create_knockback_travel_object(body, motion, sprite, actor);
        }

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
            begin_actor_display_action(body, motion, sprite, manoeva_frame_set);
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            s32 sub, m;
            m = sprite->tile_x;
            m <<= 6;
            sub = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((m - sub) << 15) / timer;
            sub = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v =
                ((tile_origin(sprite->tile_y) - sub) << 15) /
                body->action_timer;
        }

        body->tail.scratch.manoeva.timer--;
        if (body->tail.scratch.manoeva.timer == 0) {
            create_knockback_travel_object(body, motion, sprite, actor);
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
            sprite->tile_y);

        value = (s32)g_dungeon_status.pending_display_owner;
        if (value == (s32)NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = value & ~DISPLAY_OWNER_BUSY;
        }
        body->action_callback.handler = update_manoeva_behavior;
    }
}
