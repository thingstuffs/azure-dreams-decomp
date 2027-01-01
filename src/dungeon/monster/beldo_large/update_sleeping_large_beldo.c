#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/entity.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/awareness.h"

/* Runs large Beldo's sleep: lies down, gets a chance to wake on turns taken near the player, then returns to
 * multi-form control. */
void update_sleeping_beldo_large(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    SpriteFrameState *actor_sprite;

    DungeonGlobalStatus *dungeon_status;
    ActorActionHandler resume_handler;
    SpriteFrameState *reference_tile;
    DungeonGlobalStatus *activity_status;
    s32 pending_actions;
    s32 pose;
    s32 actor_flags;
    s8 room_index;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        pose = body->tail.scratch.beldo_large.pose;
        if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_sleep_direction_frames, actor->creature.facing);
        }
        activity_status = &g_dungeon_status;
        pending_actions = (activity_status->activity_counts.parts.pending_action_count);
        pending_actions--;
        activity_status->activity_counts.parts.pending_action_count = pending_actions;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        pose = body->tail.scratch.beldo_large.pose;
        if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
            if (sprite->frameTable != beldo_large_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_large_sleep_direction_frames, actor->creature.facing);
            }
        }
        actor_sprite = sprite;
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            pose = body->tail.scratch.beldo_large.pose;
            if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
                SELECT_VIEW_FRAMES(actor_sprite, beldo_large_wake_direction_frames, actor->creature.facing);
            }
        } else {
            dungeon_status = &g_dungeon_status;
            if (dungeon_status->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, actor_sprite, NULL) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, position, actor_sprite, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, actor_sprite, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, actor_sprite, actor);
                update_carried_beldo_large(body, position, actor_sprite, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                reference_tile = &reference_tile_object;
                room_index = actor_sprite->room_index;
                if ((room_index == reference_tile->room_index && room_index >= 0) ||
                    get_tile_chebyshev_distance(reference_tile, actor_sprite) < WAKE_RANGE_TILES) {
                    if ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            pose = body->tail.scratch.beldo_large.pose;
            if (pose == 0xE || (pose < 0xF ? pose == 0xD : pose == 0xF)) {
                SELECT_VIEW_FRAMES(actor_sprite, beldo_large_wake_direction_frames, actor->creature.facing);
            }
        }
        if (actor_sprite->flags & SPRITE_OFFSCREEN) {
            break;
        }
        activity_status = &g_dungeon_status;
        pending_actions = (activity_status->activity_counts.parts.pending_action_count);
        pending_actions++;
        activity_status->activity_counts.parts.pending_action_count = pending_actions;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        actor_sprite = sprite;
        if (!(actor_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        activity_status = &g_dungeon_status;
        pending_actions = (activity_status->activity_counts.parts.pending_action_count);
        pending_actions--;
        activity_status->activity_counts.parts.pending_action_count = pending_actions;
        break;

    default:
        return;
    }
    resume_handler = &update_beldo_large_turn;
    body->action_callback.handler = resume_handler;
}
