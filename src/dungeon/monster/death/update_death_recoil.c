#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/state_ids.h"

/* Applies the HP change; at zero HP starts the defeat sequence, else holds Death in place, recenters it and returns
 * to its action dispatch. */
void update_death_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 delay;
    ObjectNodeHeader *owner_node;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_actor_hp_delta(actor);
        position->velocity_x.v = position->velocity_y.v = 0;
        body->action_phase++;

        if (actor->creature.hp == 0) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, position, sprite, death_defeat_direction_frames);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
            return;
        }
        if (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            delay = ACTOR_RECOIL_FALLBACK_TICKS;
        } else {
            delay = RECOIL_WAIT_FOR_ANIMATION;
        }
        body->action_timer = delay;
                        /* fall through */

    case ACTOR_RECOIL_IN_PLACE_WAIT:
        position->velocity_x.v = position->velocity_y.v = 0;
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
            begin_actor_defeat_with_frames(body, position, sprite, death_defeat_direction_frames);
            return;
        } else {
            body->action_timer = 2;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_IN_PLACE_SETTLE:
        if (body->action_timer != 0) {
            position->velocity_x.v = position->velocity_y.v = 0;
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        owner_node = g_dungeon_status.pending_display_owner;
        if (owner_node == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(owner_node);
        }
        body->action_callback.handler = update_death_turn;
        return;

    default:
        return;
    }
}
