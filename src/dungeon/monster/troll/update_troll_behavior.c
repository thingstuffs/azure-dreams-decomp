#include "shared/item_ids.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/troll/update_actor_activity_state.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/troll.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/troll_frames.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Updates actor animation, facing, and actions from its dungeon state. */
/* Selects Troll's movement, attacks, spells, and turn processing using separate sprite tables for each
 * sword (SwordId). */
void update_troll_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 path_info;
    s32 state_flags;
    s32 action_id;
    s32 heading;
    ActorRecord *player;
    s8 room_id;
    u16 action_flags;
    s32 transition_mode;
    s32 action_mode;
    s32 anim_mode;
    s32 idle_mode;
    s32 effect_mode;
    s32 rest_mode;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_troll_stored_path(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        anim_mode = actor->creature.carried_item.subtype;
        switch (anim_mode) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable == &troll_kind13_direction_frames) {
                return;
            }
            sprite->frameTable = &troll_frame_set_8;
            select_sprite_entry(sprite, troll_frame_set_8[VIEW_DIRECTION(actor->creature.facing)], 0);
            return;
        case ITEM_HAMMER:
            if (sprite->frameTable == &troll_kind14_direction_frames) {
                return;
            }
            sprite->frameTable = &troll_frame_set_9;
            select_sprite_entry(sprite, troll_frame_set_9[VIEW_DIRECTION(actor->creature.facing)], 0);
            return;
        case ITEM_BOW_GUN:
            if (sprite->frameTable == &troll_kind15_direction_frames) {
                return;
            }
            sprite->frameTable = &troll_frame_set_10;
            select_sprite_entry(sprite, troll_frame_set_10[VIEW_DIRECTION(actor->creature.facing)], 0);
            return;
        }
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        transition_mode = actor->creature.carried_item.subtype;
        switch (transition_mode) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable == &troll_kind13_direction_frames) {
                body->action_id = ACTOR_STATE_ASLEEP;
                body->action_phase = ACTOR_REST_WAIT;
                body->action_callback.handler = 0;
                actor->creature.state_flags &= ~ACTOR_HOVERING;
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_frame_set_8) != 0) {
                return;
            }
            break;
        case ITEM_HAMMER:
            if (sprite->frameTable == &troll_kind14_direction_frames) {
                body->action_id = ACTOR_STATE_ASLEEP;
                body->action_phase = ACTOR_REST_WAIT;
                body->action_callback.handler = 0;
                actor->creature.state_flags &= ~ACTOR_HOVERING;
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_frame_set_9) != 0) {
                return;
            }
            break;
        case ITEM_BOW_GUN:
            if (sprite->frameTable == &troll_kind15_direction_frames) {
                body->action_id = ACTOR_STATE_ASLEEP;
                body->action_phase = ACTOR_REST_WAIT;
                body->action_callback.handler = 0;
                actor->creature.state_flags &= ~ACTOR_HOVERING;
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_frame_set_10) != 0) {
                return;
            }
            break;
        }
    } else {
    }
    if (!(dungeon_status_flags_alias & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            idle_mode = actor->creature.carried_item.subtype;
            switch (idle_mode) {
            case ITEM_TROLL_SWORD:
                if (sprite->frameTable != &troll_form_13_idle_direction_frames) {
                    sprite->frameTable = &troll_form_13_idle_direction_frames;
                    select_sprite_entry(sprite, troll_form_13_idle_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
                }
                break;
            case ITEM_HAMMER:
                if (sprite->frameTable != &troll_form_14_idle_direction_frames) {
                    sprite->frameTable = &troll_form_14_idle_direction_frames;
                    select_sprite_entry(sprite, troll_form_14_idle_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
                }
                break;
            case ITEM_BOW_GUN:
                if (sprite->frameTable != &troll_ranged_form_idle_direction_frames) {
                    sprite->frameTable = &troll_ranged_form_idle_direction_frames;
                    select_sprite_entry(sprite, troll_ranged_form_idle_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
                }
                break;
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }
        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            effect_mode = actor->creature.carried_item.subtype;
            switch (effect_mode) {
            case ITEM_TROLL_SWORD:
                if (apply_healing_or_begin_recoil(body, position, sprite, troll_sword_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case ITEM_HAMMER:
                if (apply_healing_or_begin_recoil(body, position, sprite, troll_hammer_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case ITEM_BOW_GUN:
                if (apply_healing_or_begin_recoil(body, position, sprite, troll_bow_gun_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            }
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_troll_parent_motion(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }
    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;
    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) {
            choose_troll_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (func_80173EAC(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                choose_troll_move(body, position, sprite, actor);
                return;
            }
        }
        action_id = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_begin_troll_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_troll_attack(body, position, sprite, actor);
            return;
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &path_info);
            player = primary_actor_record;
            actor->creature.facing = heading;
            if (player->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
        /* fallthrough */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            action_mode = actor->creature.carried_item.subtype;
            switch (action_mode) {
            case ITEM_TROLL_SWORD:
                begin_actor_spell_action(body, position, sprite, &troll_form_13_spell_direction_frames, &update_troll_behavior);
                return;
            case ITEM_HAMMER:
                begin_actor_spell_action(body, position, sprite, &troll_form_14_spell_direction_frames, &update_troll_behavior);
                return;
            case ITEM_BOW_GUN:
                begin_actor_spell_action(body, position, sprite, &troll_ranged_form_spell_direction_frames, &update_troll_behavior);
                return;
            }
            return;
        case TURN_ACTION_MOVE:
        default:
            choose_troll_move(body, position, sprite, actor);
            return;
        }
    }
    state_flags = actor->creature.state_flags;
    if ((state_flags & ACTOR_PLAYER_SIDE) || (room_id >= 0 && (dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) || (state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            return;
        }
    } else {
        if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
            actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &path_info);
        }
        if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
            return;
        }
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    rest_mode = actor->creature.carried_item.subtype;
    switch (rest_mode) {
    case ITEM_TROLL_SWORD:
        if (sprite->frameTable != troll_form_13_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_form_13_idle_direction_frames, actor->creature.facing);
        }
        break;
    case ITEM_HAMMER:
        if (sprite->frameTable != troll_form_14_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_form_14_idle_direction_frames, actor->creature.facing);
        }
        break;
    case ITEM_BOW_GUN:
        if (sprite->frameTable != troll_ranged_form_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_ranged_form_idle_direction_frames, actor->creature.facing);
        }
        break;
    default:
        return;
    }
}
