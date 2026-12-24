#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/entity/effect_slots.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"


#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/hikewne_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum HikewneSleepPhase {
    HIKEWNE_SLEEP_BEGIN = 0, /* wait for the end of the running frames */
    HIKEWNE_SLEEP_SINK = 1, /* wait for the height to reach 0 */
    HIKEWNE_SLEEP_LIE_DOWN = 2, /* wait three ticks */
    HIKEWNE_SLEEP_WAIT = 3, /* wait asleep; if it is off screen when the sleep ends, give control back at once */
    HIKEWNE_SLEEP_WAKE = 4, /* wait for the end of the first frames after the sleep */
    HIKEWNE_SLEEP_END = 5, /* wait five ticks, then give control back */
};

/* Advances the actor state sequence and selects effects for its facing direction. */
/* Animates Hikewne's status-slot-1 entry and recovery, updates MP and turns while active, then restores
 * its normal callback. */
void update_sleeping_hikewne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {

    switch (body->action_phase) {
    case HIKEWNE_SLEEP_BEGIN:
    {
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_sleep_transition_direction_frames, actor->facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;
    }

    case HIKEWNE_SLEEP_SINK:
    {
        if (body->height_offset.parts.high != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_frame_set_1, actor->facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case HIKEWNE_SLEEP_LIE_DOWN:
    {
        if (body->action_timer++ < 2) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_frame_set_2, actor->facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case HIKEWNE_SLEEP_WAIT:
    {
        if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            DungeonGlobalStatus *dungeon_state = &g_dungeon_status;
            s32 actor_flags;

            if ((dungeon_state->flags & TURN_ACTORS_MOVE) != 0) {
                return;
            }

            if ((actor->hp_delta != 0) &&
                begin_ready_actor_directional_action(body, position, sprite, 0)) {
                return;
            }

            if (actor->mp == 0) {
                if ((dungeon_state->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) != 0) {
                    return;
                }
                advance_actor_pending_action(body, position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->flags1C;
            if ((actor_flags & ACTOR_PUSH_PENDING) != 0) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if ((actor_flags & ACTOR_LIFTED) != 0) {
                begin_actor_move_to_target_facing(body, position, sprite, actor);
                body->height_offset.parts.high -= body->action_work.parts.high;
                body->action_work.parts.high = 0;
                body->action_count = 0;
                update_directional_sprite_state_and_signals(body, position, sprite, actor);
                return;
            }

            if (actor->pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *owner = primary_actor_record;

                if (check_entity_relation(actor,
                        NODE_BODY(owner->previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                SpriteFrameState *room_base = &reference_tile_object;
                s8 room_id = sprite->room_index;

                if ((room_id == room_base->room_index && room_id >= 0) || get_tile_chebyshev_distance(room_base, sprite) < 2) {
                    if ((generate_random_value() & 7) == 0) {
                        clear_slots_of_type(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_frame_set_3, actor->facing);
        if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;
    }

    case HIKEWNE_SLEEP_WAKE:
    {

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        actor->flags1C |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, hikewne_sleep_transition_direction_frames, actor->facing);
        body->action_timer = 0;
        body->action_phase++;
        return;
    }

    case HIKEWNE_SLEEP_END:
    {
        if (body->action_timer++ < 4) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_frame_set, actor->facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        break;
    }
    default:
        return;
    }

    body->action_callback.handler = update_hikewne_actor_behavior;
}
