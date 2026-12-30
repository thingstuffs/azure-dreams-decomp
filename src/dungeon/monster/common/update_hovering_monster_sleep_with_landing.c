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
#include "dungeon/actor/awareness.h"

/* Animates a hovering monster (Hikewne, Beldo) that lands to sleep, and its waking; takes its sleeping turns, in which
 * it may wake if the player is near, then hands back to its behavior. */
void update_sleeping_hovering_monster_with_landing(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *sprite, ActorRecord *actor) {

    switch (body->action_phase) {
    case HOVERING_SLEEP_BEGIN:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_sleep_transition_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_phase++;
        return;

    case HOVERING_SLEEP_SINK:
        if (body->height_offset.parts.high != 0) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_lie_down_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HOVERING_SLEEP_LIE_DOWN:
        if (body->action_timer++ < 2) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_sleep_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HOVERING_SLEEP_WAIT:
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            DungeonGlobalStatus *dungeon_state = &g_dungeon_status;
            s32 actor_flags;

            if ((dungeon_state->flags & TURN_ACTORS_MOVE) != 0) {
                return;
            }

            if ((actor->creature.hp_delta != 0) &&
                apply_healing_or_begin_recoil(body, position, sprite, NULL)) {
                return;
            }

            if (actor->creature.mp == 0) {
                if ((dungeon_state->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) != 0) {
                    return;
                }
                begin_actor_out_of_mp(body, position, sprite, actor);
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }

            actor_flags = actor->creature.state_flags;
            if ((actor_flags & ACTOR_PUSH_PENDING) != 0) {
                begin_pushed_actor_move(body, position, sprite, actor);
                return;
            }

            if ((actor_flags & ACTOR_LIFTED) != 0) {
                begin_carried_actor_state(body, position, sprite, actor);
                body->height_offset.parts.high -= body->action_work.parts.high;
                body->action_work.parts.high = 0;
                body->action_count = 0;
                update_carried_hikewne(body, position, sprite, actor);
                return;
            }

            if (actor->creature.pending_turn_updates == 0) {
                return;
            }

            if (has_pending_actor_or_turn_action(actor) != 0) {
                ActorRecord *primary_actor = primary_actor_record;

                if (move_actor_after_in_turn_order(actor,
                                                   NODE_BODY(primary_actor->creature.previous_actor_header)) != 0) {
                    return;
                }
            }

            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                SpriteFrameState *reference_tile = &reference_tile_object;
                s8 room_id = sprite->room_index;

                if ((room_id == reference_tile->room_index && room_id >= 0) ||
                    get_tile_chebyshev_distance(reference_tile, sprite) < WAKE_RANGE_TILES) {
                    if ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_wake_direction_frames, actor->creature.facing);
        if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
            break;
        }
        body->action_phase++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;

    case HOVERING_SLEEP_WAKE:
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        SELECT_VIEW_FRAMES(sprite, hikewne_sleep_transition_direction_frames, actor->creature.facing);
        body->action_timer = 0;
        body->action_phase++;
        return;

    case HOVERING_SLEEP_END:
        if (body->action_timer++ < 4) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, hikewne_reset_direction_frames, actor->creature.facing);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        break;
    default:
        return;
    }

    body->action_callback.handler = update_hikewne_turn;
}
