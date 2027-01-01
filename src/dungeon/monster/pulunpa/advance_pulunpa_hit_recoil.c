#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_direction_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Applies Pulunpa's pending HP change and plays the recoil, then settles it on its tile; at 0 HP starts its defeat,
 * which can also set the state of a recorded familiar slot. */
void update_pulunpa_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
            if (body->action_data.pulunpa.alternate_variant != 0) {
                begin_actor_defeat_with_frames(body, position, sprite, pulunpa_alternate_recoil_frames);
                if (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0) {
                    dungeon_player_actor->familiar_slot_state[body->tail.scratch.pulunpa.recalled_slot_plus_one - 1] =
                        COLLAR_AVAILABLE;
                }
                return;
            }
            begin_actor_defeat_with_frames(body, position, sprite, pulunpa_default_recoil_frames);
            return;
        }

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_SETTLE;
            return;
        }
        body->action_timer = (actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP))
                                 ? ACTOR_RECOIL_FALLBACK_TICKS
                                 : RECOIL_WAIT_FOR_ANIMATION;
                        /* fall through */

    case ACTOR_RECOIL_SLIDE:
        position->velocity_x.v -= position->velocity_x.v / 4;
        position->velocity_y.v -= position->velocity_y.v / 4;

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
            if (body->action_data.pulunpa.alternate_variant != 0) {
                begin_actor_defeat_with_frames(body, position, sprite, pulunpa_alternate_recoil_frames);
                if (body->tail.scratch.pulunpa.recalled_slot_plus_one != 0) {
                    dungeon_player_actor->familiar_slot_state[body->tail.scratch.pulunpa.recalled_slot_plus_one - 1] =
                        COLLAR_AVAILABLE;
                }
                return;
            }
            begin_actor_defeat_with_frames(body, position, sprite, pulunpa_default_recoil_frames);
            return;
        }
        body->action_timer = 8;
        body->action_phase++;
        return;

    case ACTOR_RECOIL_SETTLE:
        if (body->action_timer > 0) {
            position->velocity_x.v =
                ((sprite->tile_x * TILE_SIZE + TILE_SIZE / 2 - position->x.w.i) << 16) / body->action_timer;
            position->velocity_y.v =
                ((sprite->tile_y * TILE_SIZE + TILE_SIZE / 2 - position->y.w.i) << 16) / body->action_timer;
        }

        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(actor)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        if (body->action_data.pulunpa.alternate_variant != 0) {
            body->action_callback.handler = update_pulunpa_turn;
        } else {
            body->action_callback.handler = dispatch_monster_actions_without_special;
        }
        return;

    default:
        return;
    }
}
