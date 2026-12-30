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

/* Apply the hit and start defeat at zero HP. Otherwise slide back to the tile centre with a one-in-four chance to
 * attempt a split. */
void update_manoeva_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 timer;
    ObjectNodeHeader *owner_node;
    s32 split_roll;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        spawn_manoeva_particle_burst(position, sprite);
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            -dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        position->velocity_y.v =
            -dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 15;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, manoeva_defeat_direction_frames);
            return;
        }
        split_roll = generate_random_value() & 3;
        if (sprite->flags & SPRITE_OFFSCREEN) {
            if (split_roll == 0) {
                launch_manoeva_split_if_allowed(body, position, sprite, actor);
            }
            body->tail.scratch.manoeva.timer = -1;
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        timer = RECOIL_WAIT_FOR_ANIMATION;
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = timer;
        if (split_roll != 0) {
            body->tail.scratch.manoeva.timer = -1;
        } else {
            body->tail.scratch.manoeva.timer = 1;
        }
                        /* fall through */
    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;

        body->tail.scratch.manoeva.timer--;
        if (body->tail.scratch.manoeva.timer == 0) {
            launch_manoeva_split_if_allowed(body, position, sprite, actor);
        }

        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, manoeva_defeat_direction_frames);
        } else {
            body->action_timer = 8;
            body->action_phase++;
        }
        return;
    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 15) / timer;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 15) / body->action_timer;
        }

        body->tail.scratch.manoeva.timer--;
        if (body->tail.scratch.manoeva.timer == 0) {
            launch_manoeva_split_if_allowed(body, position, sprite, actor);
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_manoeva_turn;
    }
}
