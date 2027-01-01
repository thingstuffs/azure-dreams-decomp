#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/pulunpa/pulunpa_alternate_frames.h"
#include "dungeon/monster/pulunpa_direction_frames.h"

#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"

/* Keep Pulunpa down while its MP is zero, handling pushes, lifts and turns, then wake it and return to its turn
 * routine. */
void wait_pulunpa_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u8 *active_frames;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        u8 *facing_frames;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        if (body->action_data.pulunpa.alternate_variant != 0) {
            sprite->frameTable = pulunpa_alternate_sleep_direction_frames;
        } else {
            sprite->frameTable = pulunpa_sleep_direction_frames;
        }
        facing_frames = sprite->frameTable;
        select_sprite_entry(
            sprite,
            facing_frames[VIEW_DIRECTION(actor->creature.facing)],
            0);
        goto increment_state;
    }

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            if (body->action_data.pulunpa.alternate_variant != 0) {
                sprite->frameTable = pulunpa_alternate_active_frames;
            } else {
                sprite->frameTable = pulunpa_default_active_frames;
            }
        } else {
            if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
                return;
            }

            if ((actor->creature.hp_delta != 0) &&
                apply_healing_or_begin_recoil(body, position, sprite, NULL)) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if (actor->creature.state_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, sprite, actor);
                update_carried_pulunpa(body, position, sprite, actor);
                return;
            }

            if (actor->creature.pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                ObjectNodeHeader *previous_node;
                ActorRecord *previous_actor;
                ActorRecord *primary_actor;

                primary_actor = primary_actor_record;

                previous_node = primary_actor->creature.previous_actor_header;
                previous_actor = NODE_BODY(previous_node);
                if (move_actor_after_in_turn_order(
                        actor, previous_actor) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (actor->creature.mp == 0) {
                return;
            }

            if (body->action_data.pulunpa.alternate_variant != 0) {
                sprite->frameTable = pulunpa_alternate_active_frames;
            } else {
                sprite->frameTable = pulunpa_default_active_frames;
            }
        }
        active_frames = sprite->frameTable;
        select_sprite_entry(
            sprite,
            active_frames[VIEW_DIRECTION(actor->creature.facing)],
            0);

        g_dungeon_status.activity_counts.parts.pending_action_count++;

increment_state:
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        if (body->action_data.pulunpa.alternate_variant != 0) {
            body->action_callback.handler = update_pulunpa_turn;
        } else {
            body->action_callback.handler = dispatch_monster_actions_without_special;
        }
        return;
    }
}
