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



s16 get_tile_chebyshev_distance(void *, void *);
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/beldo_large_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Processes object action states, dispatches actor actions, and updates directional tiles. */
void update_beldo_large_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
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
            sprite->frameTable = beldo_large_frame_set_4;
            select_sprite_entry(sprite, beldo_large_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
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
            if (sprite->frameTable != beldo_large_frame_set_4) {
                sprite->frameTable = beldo_large_frame_set_4;
                select_sprite_entry(sprite, beldo_large_frame_set_4[VIEW_DIRECTION(actor->facing)], 0);
            }
        }
        target = sprite;
        if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            obj_kind = body->tail.scratch.beldo_large.pose;
            if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
                target->frameTable = beldo_large_frame_set_7;
                select_sprite_entry(target, beldo_large_frame_set_7[VIEW_DIRECTION(actor->facing)], 0);
            }
        } else {
            held_base = &g_dungeon_status;
            if (held_base->flags & TURN_ACTORS_MOVE) {
                return;
            }
            if (actor->hp_delta != 0) {
                if (begin_ready_actor_directional_action(body, position, target, 0) != 0) {
                    return;
                }
            }
            if (actor->mp == 0) {
                if (held_base->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                    return;
                }
                advance_actor_pending_action(body, position, target, actor);
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return;
            }
            actor_flags = actor->flags1C;
            if (actor_flags & ACTOR_PUSH_PENDING) {
                begin_pushed_actor_move(body, position, target, actor);
                return;
            }
            if (actor_flags & ACTOR_LIFTED) {
                begin_actor_move_to_target_facing(body, position, target, actor);
                update_multi_form_actor_movement(body, position, target, actor);
                return;
            }
            if (actor->pending_turn_updates == 0) {
                return;
            }
            if (has_pending_actor_or_turn_action(actor) != 0) {
                if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor);
            on_actor_status_updated(actor);
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                room_base = &reference_tile_object;
                target_room = target->room_index;
                if (!(((target_room != room_base->room_index) || (target_room < 0))
                      && get_tile_chebyshev_distance(room_base, target) >= 2)) {
                    if ((generate_random_value() & 7) == 0) {
                        clear_slots_of_type(actor, STATUS_SLEEP);
                    }
                }
            }
            if ((s16)get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
                return;
            }
            obj_kind = body->tail.scratch.beldo_large.pose;
            if (obj_kind == 0xE || (obj_kind < 0xF ? obj_kind == 0xD : obj_kind == 0xF)) {
                target->frameTable = beldo_large_frame_set_7;
                select_sprite_entry(target, beldo_large_frame_set_7[VIEW_DIRECTION(actor->facing)], 0);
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
    callback = &beldo_large_action_resume_address;
    body->action_callback.address = callback;
}
