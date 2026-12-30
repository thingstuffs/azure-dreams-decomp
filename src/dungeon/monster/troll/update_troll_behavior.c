#include "shared/item_ids.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/troll/troll_sleep_mp_recovery_and_carried_motion.h"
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
#include "dungeon/monster/dragon/transition_effect.h"

static __inline__ void enter_troll_sleep_wait(ActorRecord *body, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_ASLEEP;
    body->action_phase = ACTOR_REST_WAIT;
    body->action_callback.handler = NULL;
    actor->creature.state_flags &= ~ACTOR_HOVERING;
}

/* Selects Troll's movement, attacks, spells, and turn processing using separate sprite tables for each
 * sword (SwordId). */
void update_troll_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 facing_flags;
    s32 state_flags;
    s32 action_code;
    s32 heading;
    s8 room_id;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_troll_stored_path(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        switch (actor->creature.carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable == &troll_sword_sleep_direction_frames) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, troll_sword_reset_direction_frames, actor->creature.facing);
            return;
        case ITEM_HAMMER:
            if (sprite->frameTable == &troll_hammer_sleep_direction_frames) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, troll_hammer_reset_direction_frames, actor->creature.facing);
            return;
        case ITEM_BOW_GUN:
            if (sprite->frameTable == &troll_bow_gun_sleep_direction_frames) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, troll_bow_gun_reset_direction_frames, actor->creature.facing);
            return;
        }
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        switch (actor->creature.carried_item.subtype) {
        case ITEM_TROLL_SWORD:
            if (sprite->frameTable == &troll_sword_sleep_direction_frames) {
                enter_troll_sleep_wait(body, actor);
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_sword_reset_direction_frames) != 0) {
                return;
            }
            break;
        case ITEM_HAMMER:
            if (sprite->frameTable == &troll_hammer_sleep_direction_frames) {
                enter_troll_sleep_wait(body, actor);
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_hammer_reset_direction_frames) != 0) {
                return;
            }
            break;
        case ITEM_BOW_GUN:
            if (sprite->frameTable == &troll_bow_gun_sleep_direction_frames) {
                enter_troll_sleep_wait(body, actor);
                return;
            }
            if (try_begin_actor_sleep(body, position, sprite, &troll_bow_gun_reset_direction_frames) != 0) {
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
            switch (actor->creature.carried_item.subtype) {
            case ITEM_TROLL_SWORD:
                if (sprite->frameTable != &troll_sword_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, troll_sword_idle_direction_frames, actor->creature.facing);
                }
                break;
            case ITEM_HAMMER:
                if (sprite->frameTable != &troll_hammer_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, troll_hammer_idle_direction_frames, actor->creature.facing);
                }
                break;
            case ITEM_BOW_GUN:
                if (sprite->frameTable != &troll_bow_gun_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, troll_bow_gun_idle_direction_frames, actor->creature.facing);
                }
                break;
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }
        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            switch (actor->creature.carried_item.subtype) {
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
            update_carried_troll(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }
    room_id = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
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
                if (move_actor_after_in_turn_order(
                        actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_troll_move(body, position, sprite, actor);
                return;
            }
        }
        action_code = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_code) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_troll_attack(body, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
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
            heading = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                           reference_tile_object.tile_y, &facing_flags);
            actor->creature.facing = heading;
            if (primary_actor_record->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(actor);
                return;
            }
        /* fallthrough */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            switch (actor->creature.carried_item.subtype) {
            case ITEM_TROLL_SWORD:
                begin_actor_spell_action(body, position, sprite, &troll_sword_spell_direction_frames,
                                         &update_troll_turn);
                return;
            case ITEM_HAMMER:
                begin_actor_spell_action(body, position, sprite, &troll_hammer_spell_direction_frames,
                                         &update_troll_turn);
                return;
            case ITEM_BOW_GUN:
                begin_actor_spell_action(body, position, sprite, &troll_bow_gun_spell_direction_frames,
                                         &update_troll_turn);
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
    if (!((state_flags & ACTOR_PLAYER_SIDE) ||
          (room_id >= 0 && (dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) ||
          (state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)))) {
        if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                      reference_tile_object.tile_y) != 0) {
            actor->creature.facing =
                get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                     reference_tile_object.tile_y, &facing_flags);
        }
    }
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    switch (actor->creature.carried_item.subtype) {
    case ITEM_TROLL_SWORD:
        if (sprite->frameTable != troll_sword_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_sword_idle_direction_frames, actor->creature.facing);
        }
        break;
    case ITEM_HAMMER:
        if (sprite->frameTable != troll_hammer_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_hammer_idle_direction_frames, actor->creature.facing);
        }
        break;
    case ITEM_BOW_GUN:
        if (sprite->frameTable != troll_bow_gun_idle_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, troll_bow_gun_idle_direction_frames, actor->creature.facing);
        }
        break;
    default:
        return;
    }
}
