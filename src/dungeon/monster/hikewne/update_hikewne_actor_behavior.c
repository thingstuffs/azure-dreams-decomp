#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne_frames.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Updates actor behavior, animation, and facing from its status and current tile. */
void update_hikewne_actor_behavior(ActorRecord *actor_head, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 distance;
    s32 flags;
    s8 tile_index;
    s16 angle;
    u16 action_flags;
    ActorActionHandler callback;
    ActorRecord *owner;
    ActorRecord *actor_tail;
#define actor_arg actor_head
#define context_arg context

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor_head->action_id = ACTOR_STATE_NO_OP;
        advance_actor_along_queued_path(actor_head, context, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        advance_actor_pending_action(actor_head, context, sprite, actor);
        if (sprite->frameTable == hikewne_frame_set_2) {
            return;
        }
        sprite->frameTable = hikewne_frame_set_1;
        select_sprite_entry(
            sprite,
            hikewne_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == hikewne_frame_set_2) {
            actor_head->action_id = ACTOR_STATE_ASLEEP;
            actor_head->action_phase = 1;
            actor_head->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor_head, context, sprite, hikewne_frame_set) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor_head, context, sprite, actor);
            return;
        }

        if (actor_head->action_id != ACTOR_STATE_NO_OP) {
            actor_head->action_id = ACTOR_STATE_NO_OP;
        }

        if ((sprite->frameTable != hikewne_direction_frames) &&
            (sprite->frameTable != hikewne_alt_direction_frames)) {
            sprite->frameTable = hikewne_direction_frames;
            select_sprite_entry(
                sprite,
                hikewne_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            sprite->frame_ticks = 1;
            actor_head->action_work.parts.high = 0;
            actor_head->action_count = 0;
        }

        actor->flags1C |= ACTOR_HOVERING;
        actor_head->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor_head, context, sprite, hikewne_frame_set_18) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor_head, context, sprite, actor);
            actor_head->height_offset.parts.high -= actor_head->action_work.parts.high;
            actor_head->action_work.parts.high = 0;
            actor_head->action_count = 0;
            update_directional_sprite_state_and_signals(actor_head, context, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(actor_head, context, sprite, actor);
        }
    }

    actor_tail = actor_head;
#undef actor_arg
#define actor_arg actor_tail
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_hikewne_move(actor_head, context, sprite, actor);
            return;
        }
        action_flags = actor->action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(actor_head, context, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_hikewne_move(actor_head, context, sprite, actor);
                return;
            }
        }

        switch ((actor->action_flags & ACTOR_ACTION_CODE_MASK) - 1) {
        case TURN_ACTION_ATTACK - 1:
        case TURN_ACTION_SPECIAL - 1:
        case TURN_ACTION_SPECIAL_2 - 1:
            if (try_hikewne_attack(actor_head, context, sprite, actor) != 0) {
                return;
            }
            begin_hikewne_attack(actor_head, context, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1 - 1:
        case TURN_ACTION_COMBINED_2 - 1:
        case TURN_ACTION_COMBINED_3 - 1:
            angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            owner = primary_actor_record;
            actor->facing = angle;
            if (owner->action_id == ACTOR_STATE_ATTACK) {
                callback = update_hikewne_actor_behavior;
                begin_actor_spell_action(actor_head, context, sprite, 0, callback);
                return;
            }

        /* fallthrough */
        case TURN_ACTION_WAIT - 1:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1 - 1:
        case TURN_ACTION_ABILITY_2 - 1:
        case TURN_ACTION_ABILITY_3 - 1:
            callback = update_hikewne_actor_behavior;

            begin_actor_spell_action(actor_head, context, sprite, 0, callback);
            return;

        default:
            choose_hikewne_move(actor_head, context, sprite, actor);
            return;
        }
    }

    flags = actor->flags1C;
    if (flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (tile_index >= 0) {
        if (dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }

    if (test_neighbor_position_relation(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    actor->facing = get_rounded_facing_and_rounding_flag(
        sprite->tile_x, sprite->tile_y,
        reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
#undef actor_arg
#undef context_arg
}
