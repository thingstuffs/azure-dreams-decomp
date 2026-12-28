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

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(actor_head, context, sprite, actor);
        if (sprite->frameTable == hikewne_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, hikewne_lie_down_direction_frames, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == hikewne_sleep_direction_frames) {
            actor_head->action_id = ACTOR_STATE_ASLEEP;
            actor_head->action_phase = HOVERING_SLEEP_SINK;
            actor_head->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor_head, context, sprite, hikewne_reset_direction_frames) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor_head, context, sprite, actor);
            return;
        }

        if (actor_head->action_id != ACTOR_STATE_NO_OP) {
            actor_head->action_id = ACTOR_STATE_NO_OP;
        }

        if ((sprite->frameTable != hikewne_direction_frames) &&
            (sprite->frameTable != hikewne_alt_direction_frames)) {
            SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, actor->creature.facing);
            sprite->frame_ticks = 1;
            actor_head->action_work.parts.high = 0;
            actor_head->action_count = 0;
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        actor_head->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor_head, context, sprite, hikewne_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor_head, context, sprite, actor);
            actor_head->height_offset.parts.high -= actor_head->action_work.parts.high;
            actor_head->action_work.parts.high = 0;
            actor_head->action_count = 0;
            update_hikewne_parent_motion(actor_head, context, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(actor_head, context, sprite, actor);
        }
    }

    actor_tail = actor_head;
#undef actor_arg
#define actor_arg actor_tail
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_hovering_monster_move(actor_head, context, sprite, actor);
            return;
        }
        action_flags = actor->creature.action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(actor_head, context, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                choose_hovering_monster_move(actor_head, context, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
        case TURN_ACTION_SPECIAL_2:
            if (try_hikewne_attack(actor_head, context, sprite, actor) != 0) {
                return;
            }
            begin_hikewne_attack(actor_head, context, sprite, actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            owner = primary_actor_record;
            actor->creature.facing = angle;
            if (owner->action_id == ACTOR_STATE_ATTACK) {
                callback = update_hikewne_actor_behavior;
                begin_actor_spell_action(actor_head, context, sprite, 0, callback);
                return;
            }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            callback = update_hikewne_actor_behavior;

            begin_actor_spell_action(actor_head, context, sprite, 0, callback);
            return;

        default:
            choose_hovering_monster_move(actor_head, context, sprite, actor);
            return;
        }
    }

    flags = actor->creature.state_flags;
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

    if (are_tiles_adjacent_no_cross_room_diagonal(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    actor->creature.facing = get_rounded_facing_and_rounding_flag(
        sprite->tile_x, sprite->tile_y,
        reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
#undef actor_arg
#undef context_arg
}
