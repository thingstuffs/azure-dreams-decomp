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

/* Runs large Beldo's sleep: lies down, gets a chance to wake on turns taken near the player, then returns to
 * multi-form control. */
void update_sleeping_large_beldo(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *target;

    DungeonGlobalStatus *held_base;
    void *callback;
    SpriteFrameState *room_base;
    DungeonGlobalStatus *counter_base;
    s32 counter_value;
    s32 obj_kind;
    s32 actor_flags;
    s8 target_room;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        obj_kind = body->tail.scratch.beldo_large.pose;
        if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
            SELECT_VIEW_FRAMES(sprite, beldo_large_sleep_direction_frames, actor->creature.facing);
        }
        counter_base = &g_dungeon_status;
        counter_value = (counter_base->activity_counts.parts.pending_action_count);
        counter_value--;
        counter_base->activity_counts.parts.pending_action_count = counter_value;
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        obj_kind = body->tail.scratch.beldo_large.pose;
        if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
            if (sprite->frameTable != beldo_large_sleep_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_large_sleep_direction_frames, actor->creature.facing);
            }
        }
        target = sprite;
        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            obj_kind = body->tail.scratch.beldo_large.pose;
            if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
                SELECT_VIEW_FRAMES(target, beldo_large_wake_direction_frames, actor->creature.facing);
            }
        } else {
            held_base = &g_dungeon_status;
            if (held_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->creature.hp_delta != 0) {
                if (apply_healing_or_begin_recoil(body, position, target, 0) != 0) {
                    return;
                }
            }
            if (actor->creature.mp == 0) {
                if (held_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                begin_actor_out_of_mp(body, position, target, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->creature.state_flags;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, target, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_carried_actor_state(body, position, target, actor);
                update_multi_form_actor_movement(body, position, target, actor);
                return;
            }
            if (actor->creature.pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                room_base = &reference_tile_object;
                target_room = target->room_index;
                if (!(((target_room != room_base->room_index) || (target_room < 0))
                      && get_tile_chebyshev_distance(room_base, target) >= 2)) {
                    if ((generate_random_value() & 7) == 0) {
                        end_actor_status_effects(actor, STATUS_SLEEP);
                    }
                }
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
                return;
            }
            obj_kind = body->tail.scratch.beldo_large.pose;
            if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
                SELECT_VIEW_FRAMES(target, beldo_large_wake_direction_frames, actor->creature.facing);
            }
        }
        if (target->flags & SPRITE_OFFSCREEN) {
            break;
        }
        counter_base = &g_dungeon_status;
        counter_value = (counter_base->activity_counts.parts.pending_action_count);
        counter_value++;
        counter_base->activity_counts.parts.pending_action_count = counter_value;
        body->action_phase++;
        return;

    case ACTOR_REST_END:
        target = sprite;
        if (!(target->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        counter_base = &g_dungeon_status;
        counter_value = (counter_base->activity_counts.parts.pending_action_count);
        counter_value--;
        counter_base->activity_counts.parts.pending_action_count = counter_value;
        break;

    default:
        return;
    }
    callback = &update_multi_form_actor_control;
    body->action_callback.handler = callback;
}
