#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Applies Nyuel's pending HP change; at 0 HP starts its defeat, otherwise slows the recoil and settles Nyuel back on
 * its tile. */
void update_monster_recoil_fast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s16 timer;
    ObjectNodeHeader *owner_node;
    s32 velocity_x;
    s32 velocity_y;

    switch (body->action_phase) {
    case ACTOR_RECOIL_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v =
            dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
        position->velocity_y.v =
            dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)] << 19;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, nyuel_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            timer = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = timer;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        velocity_x = position->velocity_x.v;
        position->velocity_x.v = velocity_x - velocity_x / 4;
        velocity_y = position->velocity_y.v;
        position->velocity_y.v = velocity_y - velocity_y / 4;
        if (body->action_timer > RECOIL_WAIT_DONE) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }
        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (actor->creature.hp != 0) {
            body->action_timer = 8;
            body->action_phase++;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        begin_actor_defeat_with_frames(body, position, sprite, nyuel_defeat_direction_frames);
        return;

    case ACTOR_RECOIL_SETTLE:
        timer = body->action_timer;
        if (timer > 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) / timer;
            position->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) / body->action_timer;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) &&
            actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, nyuel_defeat_direction_frames);
            return;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

            owner_node = g_dungeon_status.pending_display_owner;
            if (owner_node == NODE_HEADER(actor)) {
                g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
            }
            body->action_callback.handler = update_nyuel_turn;
            return;
        }

    default:
        return;
    }
}
