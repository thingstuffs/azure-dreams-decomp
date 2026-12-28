#include "shared/item_ids.h"
#include "dungeon/player.h"
#include "engine/entity.h"
#include "shared/game_state.h"
#include "dungeon/level/room_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/dungeon_item_entries.h"
#include "shared/monster_ids.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/state.h"
#include "sdk/libc.h"

/* ---- ordinary callees ---- */
#include "dungeon/player/state.h"
#include "dungeon/item.h"

#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
extern s32 get_tile_chebyshev_distance();
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player/object.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon/monster/killer.h"
#include "dungeon/monster/dreamin.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/tyrant/actions.h"

/* Look up the actor on the tile immediately ahead of the creature's current facing. */
static __inline__ ActorRecord *find_forward_neighbor(ActorRecord *actor, SpriteFrameState *sprite, u16 *dir_out) {
    u16 facing = FACING_DIRECTION(actor->creature.facing);
    *dir_out = facing;
    return find_eligible_actor_at_tile_and_height(actor,
        (u16)(sprite->tile_x + dir_step_x[facing]),
        (u16)(sprite->tile_y + dir_step_y[facing]),
        actor->creature.ground_height);
}

/* Selects a creature's next action and target from its behavior, species, and nearby tiles. */
s16 select_creature_action_and_target(ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s16 upper_limit, s8 *status_out_addr)
{
    s8 room_index;
    u16 facing_2;
    u8 species;
    s32 neighbor_check;
    s16 saved_lower_limit;
    s32 case_code0 = 0;
    s32 case_code1 = 0;
    s16 tile_x;
    s16 tile_y;
    s16 slot_or_distance;
    u16 direction;
    s16 action_or_flags;
    u16 default_action;
    s32 action_result;
    s32 step_limit;
    s32 pending_action;
    s32 idle_player_dist;
    s32 idle_ally_dist;
    s32 follow_player_dist;
    s32 follow_ally_dist;
    s32 assist_player_dist;
    s32 assist_ally_dist;
    s32 ranged_distance;
    s32 distance;
    s32 distance_scaled;
    s32 idle_player_range;
    s32 idle_ally_range;
    s32 follow_player_range;
    s32 follow_ally_range;
    s32 assist_player_range;
    s32 assist_ally_range;
    s32 scan_index;
    s32 ally_index;
    s32 behavior;
    u8 behavior_byte;
    SpriteFrameState *idle_player_pos;
    SpriteFrameState *follow_player_pos;
    SpriteFrameState *assist_player_pos;
    SpriteFrameState *near_player_pos;
    SpriteFrameState *ranged_player_pos;
    SpriteFrameState *flee_player_pos;
    ActorRecord *neighbor;
    void *target;
    ActorRecord *target_actor;
    SpriteFrameState *target_pos;
    u16 slot_index;
    ActorRecord *move_target;
    ActorRecord *ally;
    s32 action_code_3;
    s32 action_code_2;
    s32 height_delta_2;
    u16 ability_flags_5;
    u16 ability_flags_4;
    u16 ability_flags_3;
    u16 ability_flags_2;
    void *body;
    ActorRecord *context;
    s32 facing_4;
    SpriteFrameState *player_pos;
    s16 height;
    s16 *tile_flags_out;
    SpriteFrameState *player_pos_2;
    u16 player_direction;
    s32 facing_3;

    default_action = 2;
    saved_lower_limit = lower_limit;
    actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        update_actor_status_and_mp(actor);
        return TURN_CHOICE_BLOCKED;
    }
    if (actor->creature.mp == 0) {
        default_action = 0;
        goto return_default;
    }
    if (has_low_actor_mp(actor) != 0) {
        if (find_nearest_floor_item_in_room(sprite, 0x60C, &tile_x, &tile_y) != 0) {
            if (actor->creature.species != MONSTER_WEADOG) {
                if (has_pending_actor_or_turn_action(actor) != 0) {
                    return TURN_CHOICE_BLOCKED;
                }
                if (tile_x == sprite->tile_x && tile_y == sprite->tile_y) {
                    s16 entry_index = find_floor_item_at_tile_and_height(tile_x, tile_y, actor->creature.ground_height);
                    if (entry_index >= 0) {
                        u8 max_hp;
                        /*
                         * BUG: this low-MP food path consumes the floor item without adding MP. The u16
                         * read is written back unchanged (the > 0x10000 test cannot pass); a creature with 1 MP
                         * still has 1 MP after eating. feed_actor_restore_mp adds 0xA00 for the same
                         * category-12, subtype-6 food before clamping.
                         */
                        s32 hp = *(u16 *)&actor->creature.mp_fraction;
                        if (0x10000 < hp) {
                            hp = 0xFFFF;
                        }
                        *(u16 *)&actor->creature.mp_fraction = hp;
                        if (actor->creature.mp != 0) {
                            actor->creature.state_flags &= ~ACTOR_MP_EMPTY;
                        }
                        max_hp = actor->creature.max_mp;
                        if (max_hp < actor->creature.mp) {
                            actor->creature.mp = max_hp;
                            actor->creature.mp_fraction = 0xFF;
                        }
                        /*
                         * BUG: clearing an arbitrary floor slot here leaves its tile's 0x800 item flag
                         * set. The clear helper updates that flag only for the player's selected floor entry.
                         * Unless this food is selected, the now-empty tile still blocks item placement;
                         * remove_floor_items_at_tile clears the flag too.
                         */
                        clear_item_slot(&dungeon_ground_items[entry_index]);
                    }
                    return TURN_CHOICE_WAIT;
                }
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    tile_x, tile_y, &slot_or_distance);
                actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
                return TURN_CHOICE_MOVE;
            }
        }
    }

    update_actor_proximity_flag(sprite, actor, saved_lower_limit, (s16)upper_limit, status_out_addr);
    if ((actor->creature.state_flags & (ACTOR_BLIND | ACTOR_CONFUSED | ACTOR_PLAYER_SIDE)) == ACTOR_PLAYER_SIDE) {
        ActorRecord *player_anchor = dungeon_player_actor;
        behavior_byte = actor->creature.ai_mode;
        if ((player_anchor->creature.state_flags & (ACTOR_PARALYZED | ACTOR_ASLEEP)) || get_entity_effect_value(&player_anchor->creature, STATUS_FROG) != 0) {
            if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                if (behavior_byte != FAMILIAR_USES_ALL) {
                    behavior_byte = FAMILIAR_ATTACKS;
                }
            }
        }
        behavior = behavior_byte;
        switch (behavior) {
        case FAMILIAR_USES_ALL:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
                s32 found_slot = find_ability_slot_by_status_effect(actor, 0x1E);
                slot_or_distance = found_slot;
                if ((s16)found_slot >= 0) {
                    if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                        idle_player_pos = &reference_tile_object;
                        idle_player_dist = get_tile_chebyshev_distance(sprite, idle_player_pos);
                        idle_player_range = get_ability_slot_range(actor, slot_or_distance);
                        if ((idle_player_dist << 16) < (idle_player_range << 16)) {
                            if (check_scaled_value_threshold(dungeon_player_actor) != 0) {
                                ActorRecord *player_target;
                                actor->creature.action_flags = (slot_or_distance + 1) | ACTOR_ACTION_PENDING;
                                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                    sprite->tile_x, sprite->tile_y,
                                    idle_player_pos->tile_x, idle_player_pos->tile_y, &slot_or_distance);
                                player_target = primary_actor_record;
                                actor->creature.target = player_target;
                                return TURN_CHOICE_HEAL;
                            }
                        }
                    }
                    ally_index = g_dungeon_status.turn_counter & 1;
                    for (scan_index = 0; scan_index < 2; scan_index++) {
                        ally = primary_actor_record->tail.player.familiars[ally_index];
                        if (ally != NULL) {
                            target_pos = NODE_HEADER(ally)->sprite;
                            idle_ally_dist = get_tile_chebyshev_distance(sprite, target_pos);
                            idle_ally_range = get_ability_slot_range(actor, slot_or_distance);
                            distance_scaled = idle_ally_dist << 16;
                            distance = distance_scaled < (idle_ally_range << 16);
                            if (distance) {
                                if (check_scaled_value_threshold(primary_actor_record->tail.player.familiars[ally_index]) != 0) {
                                    {
                                        s32 slot_action;
                                        slot_index = slot_or_distance;
                                        slot_action = slot_index + 1;
                                        slot_action |= ACTOR_ACTION_PENDING;
                                        actor->creature.action_flags = slot_action;
                                    }
                                    if (actor != primary_actor_record->tail.player.familiars[ally_index]) {
                                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                            sprite->tile_x, sprite->tile_y,
                                            target_pos->tile_x, target_pos->tile_y, &slot_or_distance);
                                    }
                                    actor->creature.target = primary_actor_record->tail.player.familiars[ally_index];
                                    return TURN_CHOICE_HEAL;
                                }
                            }
                        }
                        ally_index ^= 1;
                    }
                }
            }

            move_target = choose_nearest_target_actor(sprite, actor, 4);
            actor->creature.target = move_target;
            if (move_target == NULL) {
                break;
            }
            action_code_3 = choose_usable_ability_or_attack(actor, move_target, &direction, 0);
            action_or_flags = action_code_3;
            actor->creature.facing = direction;
            case_code0 = action_code_3;
            if ((s16)case_code0 < 0) {
                actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
                return TURN_CHOICE_MOVE;
            }
            pending_action = case_code0 | ACTOR_ACTION_PENDING;
            actor->creature.action_flags = pending_action;
            return TURN_CHOICE_ACT;

        case FAMILIAR_ATTACKS:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
                s32 found_slot = find_ability_slot_by_status_effect(actor, 0x1E);
                slot_or_distance = found_slot;
                if ((s16)found_slot >= 0) {
                    if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                        follow_player_pos = &reference_tile_object;
                        follow_player_dist = get_tile_chebyshev_distance(sprite, follow_player_pos);
                        follow_player_range = get_ability_slot_range(actor, slot_or_distance);
                        if ((follow_player_dist << 16) < (follow_player_range << 16)) {
                            if (check_scaled_value_threshold(primary_actor_record) != 0) {
                                ActorRecord *player_target;
                                s32 target_direction;
                                actor->creature.action_flags = (slot_or_distance + 1) | ACTOR_ACTION_PENDING;
                                target_direction = get_rounded_facing_and_rounding_flag(
                                    sprite->tile_x, sprite->tile_y,
                                    follow_player_pos->tile_x, follow_player_pos->tile_y, &slot_or_distance);
                                player_target = primary_actor_record;
                                actor->creature.facing = target_direction;
                                actor->creature.target = player_target;
                                return TURN_CHOICE_HEAL;
                            }
                        }
                    }
                    ally_index = g_dungeon_status.turn_counter & 1;
                    for (scan_index = 0; scan_index < 2; scan_index++) {
                        ally = primary_actor_record->tail.player.familiars[ally_index];
                        if (ally != NULL) {
                            target_pos = NODE_HEADER(ally)->sprite;
                            follow_ally_dist = get_tile_chebyshev_distance(sprite, target_pos);
                            follow_ally_range = get_ability_slot_range(actor, slot_or_distance);
                            if ((follow_ally_dist << 16) < (follow_ally_range << 16)) {
                                if (check_scaled_value_threshold(primary_actor_record->tail.player.familiars[ally_index]) != 0) {
                                    {
                                        s32 slot_action;
                                        slot_index = slot_or_distance;
                                        slot_action = slot_index + 1;
                                        slot_action |= ACTOR_ACTION_PENDING;
                                        actor->creature.action_flags = slot_action;
                                    }
                                    if (actor != primary_actor_record->tail.player.familiars[ally_index]) {
                                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                            sprite->tile_x, sprite->tile_y,
                                            target_pos->tile_x, target_pos->tile_y, &slot_or_distance);
                                    }
                                    actor->creature.target = primary_actor_record->tail.player.familiars[ally_index];
                                    return TURN_CHOICE_HEAL;
                                }
                            }
                        }
                        ally_index ^= 1;
                    }
                }
            }

            move_target = choose_nearest_target_actor(sprite, actor, -3);
            actor->creature.target = move_target;
            if (move_target == NULL) {
                break;
            }
            action_code_2 = choose_usable_ability_or_attack(actor, move_target, &direction, 0);
            action_or_flags = action_code_2;
            actor->creature.facing = direction;
            case_code1 = action_code_2;
            if ((s16)case_code1 < 4) {
                actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
                return TURN_CHOICE_MOVE;
            }
            pending_action = case_code1 | ACTOR_ACTION_PENDING;
            actor->creature.action_flags = pending_action;
            return TURN_CHOICE_ACT;

        case FAMILIAR_SUPPORTS:
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
                s32 found_slot = find_ability_slot_by_status_effect(actor, 0x1E);
                slot_or_distance = found_slot;
                if ((s16)found_slot >= 0) {
                    if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                        assist_player_pos = &reference_tile_object;
                        assist_player_dist = get_tile_chebyshev_distance(sprite, assist_player_pos);
                        assist_player_range = get_ability_slot_range(actor, slot_or_distance);
                        if ((assist_player_dist << 16) < (assist_player_range << 16)) {
                            if (check_scaled_value_threshold(primary_actor_record) != 0) {
                                if (has_pending_actor_or_turn_action(actor) != 0) {
                                    return TURN_CHOICE_BLOCKED;
                                }
                                {
                                    ActorRecord *player_target;
                                    s32 target_direction;
                                    actor->creature.action_flags = (slot_or_distance + 1) | ACTOR_ACTION_PENDING;
                                    target_direction = get_rounded_facing_and_rounding_flag(
                                        sprite->tile_x, sprite->tile_y,
                                        assist_player_pos->tile_x, assist_player_pos->tile_y, &slot_or_distance);
                                    player_target = primary_actor_record;
                                    actor->creature.facing = target_direction;
                                    actor->creature.target = player_target;
                                    return TURN_CHOICE_HEAL;
                                }
                            }
                        }
                    }
                    scan_index = 0;
                    ally_index = g_dungeon_status.turn_counter & 1;
                    do {
                        ally = primary_actor_record->tail.player.familiars[ally_index];
                        if (ally != NULL) {
                            target_pos = NODE_HEADER(ally)->sprite;
                            assist_ally_dist = get_tile_chebyshev_distance(sprite, target_pos);
                            assist_ally_range = get_ability_slot_range(actor, slot_or_distance);
                            if ((assist_ally_dist << 16) < (assist_ally_range << 16)) {
                                if (check_scaled_value_threshold(primary_actor_record->tail.player.familiars[ally_index]) != 0) {
                                    if (has_pending_actor_or_turn_action(actor) != 0) {
                                        return TURN_CHOICE_BLOCKED;
                                    }
                                    {
                                        s32 slot_action;
                                        slot_index = slot_or_distance;
                                        slot_action = slot_index + 1;
                                        slot_action |= ACTOR_ACTION_PENDING;
                                        actor->creature.action_flags = slot_action;
                                    }
                                    if (actor != primary_actor_record->tail.player.familiars[ally_index]) {
                                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                            sprite->tile_x, sprite->tile_y,
                                            target_pos->tile_x, target_pos->tile_y, &slot_or_distance);
                                    }
                                    actor->creature.target = primary_actor_record->tail.player.familiars[ally_index];
                                    return TURN_CHOICE_HEAL;
                                }
                            }
                        }
                        scan_index++;
                        ally_index ^= 1;
                    } while (scan_index < 2);
                }
                if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
                    if (has_familiar_with_combined_action() == 0) {
                        ActorRecord *player = primary_actor_record;
                        if (player->action_id == ACTOR_STATE_ATTACK) {
                            ActorRecord *player_target = player->creature.target;
                            if (player_target != NULL) {
                                if (!(player_target->creature.property_flags & ACTOR_BASE_PLAYER_SIDE)) {
                                    s32 action_code;
                                    u16 checked_action;
                                    action_or_flags = select_highest_level_ability_choice(actor, get_actor_and_equipment_elements(player_target, ACTOR_ELEMENT_MASK, 0));
                                    checked_action = action_or_flags;
                                    if ((s16)checked_action >= 0) {
                                        action_code = checked_action | ACTOR_ACTION_PENDING;
                                        actor->creature.action_flags = action_code;
                                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                            sprite->tile_x, sprite->tile_y,
                                            reference_tile_object.tile_x, reference_tile_object.tile_y, &action_or_flags);
                                        return TURN_CHOICE_COMBINED;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (has_pending_actor_or_turn_action(actor) == 0) {
                break;
            }
            return TURN_CHOICE_BLOCKED;

        case FAMILIAR_STANDS:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            move_target = find_compatible_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            default_action = 0;
            actor->creature.target = move_target;
            if (move_target != NULL) {
                s32 action_code;
                u16 move_direction;
                action_code = choose_usable_ability_or_attack(actor, move_target, &direction, 0);
                action_or_flags = action_code;
                if ((s16)action_code < 0) {
                    break;
                }
                move_direction = direction;
                actor->creature.action_flags = action_code | ACTOR_ACTION_PENDING;
                actor->creature.facing = move_direction;
                return TURN_CHOICE_ACT;
            }
        }
        if (has_pending_actor_or_turn_action(actor) == 0) {
            return default_action;
        }
        return TURN_CHOICE_BLOCKED;
    }
    if (has_pending_actor_or_turn_action(actor) != 0) {
        return TURN_CHOICE_BLOCKED;
    }
    if (actor->creature.state_flags & ACTOR_BLIND) {
        return default_action;
    }
    room_index = sprite->room_index;
    if (room_index >= 0) {
        if (dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM) {
            return default_action;
        }
    }

    if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
        s32 found_slot = find_ability_slot_by_status_effect(actor, 0x1E);
        slot_or_distance = found_slot;
        if ((s16)found_slot >= 0) {
            if (check_scaled_value_threshold(actor) != 0) {
                slot_index = slot_or_distance;
                actor->creature.target = actor;
                actor->creature.action_flags = (slot_index + 1) | ACTOR_ACTION_PENDING;
                return TURN_CHOICE_HEAL;
            }
        }
    }

    switch (actor->creature.species) {

    case MONSTER_BALOON:
        roll_actor_flag_once(actor, 0x10);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        if (neighbor->creature.species != 0) {
            break;
        }
        if (check_scaled_value_threshold(actor) == 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL_2;
        return TURN_CHOICE_SPECIAL_2;

    case MONSTER_TROLL:
        if (actor->creature.carried_item.subtype != ITEM_BOW_GUN) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        near_player_pos = &reference_tile_object;
        if ((s16)get_tile_chebyshev_distance(near_player_pos, sprite) >= 0xB) {
            break;
        }
        if (check_row_column_or_diagonal_alignment(sprite, near_player_pos) == 0) {
            break;
        }
        if (check_tile_path_clear(actor, (dungeon_player_actor)) == 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_ATTACK;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            near_player_pos->tile_x, near_player_pos->tile_y, &action_or_flags);
        return TURN_CHOICE_ACT;

    case MONSTER_GOLEM:
        roll_actor_flag_once(actor, 4);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        ranged_player_pos = &reference_tile_object;
        ranged_distance = get_tile_chebyshev_distance(ranged_player_pos, sprite);
        if ((u32)((ranged_distance - 2) & 0xFFFF) >= 7) {
            break;
        }
        if (check_row_column_or_diagonal_alignment(sprite, ranged_player_pos) == 0) {
            break;
        }
        height_delta_2 = get_actor_height_difference(actor, dungeon_player_actor);
        height_delta_2 = abs(height_delta_2);
        if (height_delta_2 >= 0x21) {
            break;
        }
        target_actor = scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing, ranged_distance);
        if (check_entity_interaction_compatibility(actor, target_actor) == 0) {
            break;
        }
        if (check_tile_path_clear(actor, target_actor) == 0) {
            break;
        }
        if (actor->tail.scratch.common.unk_AC.parts.effect_state != 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            ranged_player_pos->tile_x, ranged_player_pos->tile_y, &action_or_flags);
        return TURN_CHOICE_SPECIAL;

    case MONSTER_TYRANT:
        roll_actor_flag_once(actor, 0x20);
        ability_flags_5 = actor->action_state_flags;
        if (!(ability_flags_5 & ACTION_ROLL_WON)) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        if (ability_flags_5 & TYRANT_WILD) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &action_or_flags);
        return TURN_CHOICE_SPECIAL;

    case MONSTER_WEADOG:
        roll_actor_flag_once(actor, 0x20);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        if (sprite->room_index < 0) {
            break;
        }
        for (scan_index = 0; scan_index < 2; scan_index++) {
            ally = dungeon_player_actor->tail.player.familiars[scan_index];
            if (ally != NULL) {
                if (has_low_actor_mp(ally) != 0) {
                    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &action_or_flags);
                    return TURN_CHOICE_SPECIAL;
                }
            }
        }
        break;

    case MONSTER_GARUDA:
        roll_actor_flag_once(actor, 0x10);
        scan_index = 0;
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        do {
            ActorRecord *scan_target = dungeon_player_actor->tail.player.familiars[scan_index];
            if (scan_target != NULL) {
                s32 height_delta = get_actor_height_difference(actor, scan_target);
                height_delta = abs(height_delta);
                if (height_delta < 0x21) {
                    if (check_actor_targetable(scan_target) != 0) {
                        target_pos = NODE_HEADER(scan_target)->sprite;
                        if ((s16)get_tile_chebyshev_distance(target_pos, sprite) == 1) {
                            if (is_actor_abduct_proof(scan_target) == 0) {
                                actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
                                actor->tail.scratch.garuda.target = scan_target;
                                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                    sprite->tile_x, sprite->tile_y,
                                    target_pos->tile_x, target_pos->tile_y, &action_or_flags);
                                return TURN_CHOICE_SPECIAL;
                            }
                        }
                    }
                }
            }
            scan_index++;
        } while (scan_index < 2);
        break;

    case MONSTER_KILLER:
        roll_actor_flag_once(actor, 0x40);
        ability_flags_4 = actor->action_state_flags;
        if (ability_flags_4 & ACTION_ROLL_WON) {
            actor->action_state_flags = ability_flags_4 | KILLER_GET_SERIOUS_CHOSEN;
            break;
        }
        actor->action_state_flags = ability_flags_4 & ~KILLER_GET_SERIOUS_CHOSEN;
        break;

    case MONSTER_DREAMIN:
        roll_actor_flag_once(actor, 2);
        ability_flags_3 = actor->action_state_flags;
        actor->action_state_flags = ability_flags_3 & ~DREAMIN_HYPNOSIS_CHOSEN;
        if (!(ability_flags_3 & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        if (neighbor == NULL) {
            break;
        }
        if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
            break;
        }
        if (get_entity_effect_value(&neighbor->creature, STATUS_SLEEP) != 0) {
            break;
        }
        actor->action_state_flags |= DREAMIN_HYPNOSIS_CHOSEN;
        break;

    case MONSTER_STEALTH:
        roll_actor_flag_once(actor, 4);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        if (actor->action_data.halves.high != 0) {
            break;
        }
        if (dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_ZU:
        roll_actor_flag_once(actor, 2);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        if (neighbor == NULL) {
            break;
        }
        neighbor_check = check_entity_interaction_compatibility(actor, neighbor) << 16;
        if (neighbor_check == 0) {
            break;
        }
        if (get_entity_effect_value(&neighbor->creature, STATUS_PARALYSIS) != 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_MANDARA:
        roll_actor_flag_once(actor, 0x10);
        ability_flags_2 = actor->action_state_flags;
        actor->action_state_flags = ability_flags_2 & ~MANDARA_SPIN_CHOSEN;
        if (!(ability_flags_2 & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        target = neighbor;
        if (target == NULL) {
            break;
        }
        if (check_entity_interaction_compatibility(actor, neighbor) == 0) {
            break;
        }
        if (get_entity_effect_value(&neighbor->creature, STATUS_CONFUSION) != 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->action_state_flags |= MANDARA_SPIN_CHOSEN;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_PICKET:
        if (actor->creature.carried_item.kind == 0) {
            roll_actor_flag_once(actor, 2);
            if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
                break;
            }
            neighbor = find_forward_neighbor(actor, sprite, &direction);
            if (neighbor != dungeon_player_actor) {
                break;
            }
            actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
            return TURN_CHOICE_SPECIAL;
        }
        if (actor->creature.state_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
            break;
        }
        body = actor;
        context = body;

        refresh_actor_proximity_state(context);
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            return TURN_CHOICE_MOVE;
        }
        if (sprite->room_index >= 0) {
            select_actor_route_target(sprite, actor->route_room, actor, &actor->action_state_flags);
        } else {
            flee_player_pos = &reference_tile_object;
            if ((s16)get_tile_chebyshev_distance(sprite, flee_player_pos) == 1) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    flee_player_pos->tile_x, flee_player_pos->tile_y, &actor->action_state_flags) + ANGLE_HALF_TURN;
            }
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
        return TURN_CHOICE_MOVE;

    case MONSTER_VIPER:
        actor->action_state_flags &= ~VIPER_EGG_SEEN;
        if (actor->creature.carried_item.kind != 0) {
            break;
        }
        if (find_nearest_floor_item_in_room(sprite, 0x12, &tile_x, &tile_y) == 0) {
            break;
        }
        action_result = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, tile_x, tile_y, &actor->action_state_flags);
        {
            s32 target_x = (u16)tile_x;
            s32 target_y = (u16)tile_y;
            s32 ability_flags = actor->action_state_flags;
            s32 x_delta, y_distance, y_delta;
            actor->creature.facing = action_result;
            ability_flags |= VIPER_EGG_SEEN;
            actor->tail.scratch.common.unk_A8 = target_x;
            target_x <<= 16;
            target_x >>= 16;
            actor->tail.scratch.common.unk_AA = target_y;
            target_y <<= 16;
            target_y >>= 16;
            actor->action_state_flags = ability_flags;
            x_delta = sprite->tile_x;
            x_delta -= target_x;
            x_delta = abs(x_delta);
            tile_x = x_delta;
            idle_ally_range = x_delta;
            x_delta <<= 16;
            y_delta = sprite->tile_y - target_y;
            y_distance = y_delta;
            y_distance = abs(y_distance);
            tile_y = y_distance;
            distance = idle_ally_range;
            if (x_delta < (y_distance << 16)) {
                distance = y_distance;
            }
            if ((s16)distance == 1) {
                goto return_ability;
            }
            actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
            return TURN_CHOICE_MOVE;
        }

    case MONSTER_NAPLASS:
        roll_actor_flag_once(actor, 0x20);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_U_BOAT:
        if ((s16)get_tile_chebyshev_distance(sprite, &reference_tile_object) >= 2) {
            if (actor->tail.scratch.u_boat.submerged == 0) {
                roll_actor_flag_once(actor, 8);
                if (actor->action_state_flags & ACTION_ROLL_WON) {
                    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL_2;
                    return TURN_CHOICE_SPECIAL_2;
                }
            }
        }
        if (actor->tail.scratch.u_boat.submerged == 0) {
            break;
        }
        neighbor = find_eligible_actor_at_tile_and_height(actor, sprite->tile_x, sprite->tile_y, actor->creature.ground_height);
        if (neighbor == NULL) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
            return TURN_CHOICE_MOVE;
        }
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y, &actor->action_state_flags);
        goto return_wait;

    case MONSTER_GLACIER:
        roll_actor_flag_once(actor, 4);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        player_pos = &reference_tile_object;
        if (check_row_column_or_diagonal_alignment(sprite, player_pos) == 0) {
            break;
        }
        distance = get_tile_chebyshev_distance(player_pos, sprite);
        if ((u32)((distance - 2) & 0xFFFF) >= 7) {
            break;
        }
        height = actor->creature.ground_height;
        scan_index = 0;
        direction = ((u32)get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, player_pos->tile_x, player_pos->tile_y, &action_or_flags) >> DIRECTION_SHIFT) & DIRECTION_MASK;
        tile_x = sprite->tile_x;
        tile_y = sprite->tile_y;
        if ((s16)distance > 0) {
            u16 *x_steps = dir_step_x;
            u16 *y_steps = dir_step_y;
            do {
                s16 next_height;
                s32 next_x, next_y;
                s32 step_direction = (s16)direction;
                s32 x_step = x_steps[step_direction];
                s32 y_step = y_steps[step_direction];
                next_x = (u16)tile_x + x_step;
                next_y = (u16)tile_y + y_step;
                tile_x = next_x;
                tile_y = next_y;
                if (is_position_blocked_or_without_floor(tile_origin(next_x), tile_origin(next_y), height + 0x20) != 0) {
                    step_limit = distance;
                    break;
                }
                next_height = sample_terrain_surface_height(tile_center(tile_x), tile_center(tile_y), height - HEIGHT_STEP);
                if (next_height < height) {
                    break;
                }
                if (next_height - height >= 0x21) {
                    break;
                }
                scan_index++;
                height = next_height;
                step_limit = (s16)distance;
            } while (scan_index < step_limit);
        }
        if (scan_index != (s16)distance) {
            break;
        }
        facing_4 = direction;
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = facing_4 << DIRECTION_SHIFT;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_BLUME:
        roll_actor_flag_once(actor, 4);
        scan_index = 0;
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        do {
            ActorRecord *scan_target = dungeon_player_actor->tail.player.familiars[scan_index];
            if (scan_target != NULL) {
                s32 height_delta = get_actor_height_difference(actor, scan_target);
                height_delta = abs(height_delta);
                if (height_delta < 0x21) {
                    if (check_actor_targetable(scan_target) != 0) {
                        target_actor = scan_target;
                        if (get_entity_effect_value(&target_actor->creature, STATUS_BRAINWASH) == 0) {
                            target_pos = NODE_HEADER(scan_target)->sprite;
                            if ((s16)get_tile_chebyshev_distance(target_pos, sprite) == 1) {
                                actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
                                actor->creature.facing = get_rounded_facing_and_rounding_flag( sprite->tile_x, sprite->tile_y, target_pos->tile_x, target_pos->tile_y, &action_or_flags);
                                return TURN_CHOICE_SPECIAL;
                            }
                        }
                    }
                }
            }
            scan_index++;
        } while (scan_index < 2);
        break;

    case MONSTER_SABER:
    case MONSTER_SNOWMAN:
        neighbor = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
        if (neighbor == NULL) {
            break;
        }
        if ((u32)(neighbor->creature.species - MONSTER_WALL_OF_FIRE) >= 4) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        target_pos = NODE_HEADER(neighbor)->sprite;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y,
            target_pos->tile_x, target_pos->tile_y, &action_or_flags);
        return TURN_CHOICE_SPECIAL;

    case MONSTER_NOISE:
        roll_actor_flag_once(actor, 0x10);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        if (neighbor == NULL) {
            break;
        }
        if (!(neighbor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            break;
        }
        if (neighbor == dungeon_player_actor) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_VOLCANO:
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        roll_actor_flag_once(actor, 0x20);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        tile_flags_out = &action_or_flags;
        player_pos_2 = &reference_tile_object;
        player_direction = ((u32)get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, player_pos_2->tile_x, player_pos_2->tile_y, tile_flags_out) >> DIRECTION_SHIFT) & DIRECTION_MASK;
        direction = player_direction;
        if (get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y, player_direction, tile_flags_out) == 0) {
            break;
        }
        if (action_or_flags & 0xB712) {
            break;
        }
        if ((s16)get_tile_chebyshev_distance(player_pos_2, sprite) != 2) {
            break;
        }
        facing_3 = direction;
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = facing_3 << DIRECTION_SHIFT;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_CYCLONE:
        roll_actor_flag_once(actor, 8);
        if (!(actor->action_state_flags & ACTION_ROLL_WON)) {
            break;
        }
        neighbor = find_forward_neighbor(actor, sprite, &direction);
        target_actor = neighbor;
        if (target_actor == NULL) {
            break;
        }
        if (!(target_actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            break;
        }
        neighbor_check = target_actor->creature.species;
        if (neighbor_check == 0) {
            break;
        }
        if (get_entity_effect_value(&target_actor->creature, STATUS_PARALYSIS) != 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        return TURN_CHOICE_SPECIAL;

    case MONSTER_PULUNPA:
        if (actor->action_data.bytes[3] != 0) {
            if (actor->tail.scratch.pulunpa.recalled_slot_plus_one == 0) {
                neighbor = find_forward_neighbor(actor, sprite, &direction);
                if (neighbor != NULL) {
                    if (neighbor == dungeon_player_actor) {
                        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y,
                            reference_tile_object.tile_x, reference_tile_object.tile_y, &action_or_flags);
                        return TURN_CHOICE_SPECIAL;
                    }
                }
            }
        }
    /* fallthrough */
    default:
        break;
    }
    move_target = choose_nearest_target_actor(sprite, actor, 2);
    actor->creature.target = move_target;
    if (move_target != NULL) {
        action_result = choose_usable_ability_or_attack(actor, move_target, &direction, 1);
        action_or_flags = action_result;
        actor->creature.facing = direction;
        if ((s16)action_result < 0) {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
            return TURN_CHOICE_MOVE;
        }
        pending_action = action_result | ACTOR_ACTION_PENDING;
        actor->creature.action_flags = pending_action;
        return TURN_CHOICE_ACT;
    }
    goto check_forward_target;

return_wait:
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
    return TURN_CHOICE_MOVE;

check_forward_target:
    species = actor->creature.species;
    if (species != MONSTER_MANOEVA || (actor->creature.property_flags & ACTOR_STAND_IN)) {

        if (sprite->room_index >= 0) {
            return TURN_CHOICE_MOVE;
        }

        return default_action;
    }
    facing_2 = FACING_DIRECTION(actor->creature.facing);
    direction = facing_2;
    tile_x = sprite->tile_x + dir_step_x[facing_2];
    tile_y = sprite->tile_y + dir_step_y[facing_2];
    target = NULL;
    if (actor->tail.scratch.common.unk_AC.parts.mode == 0) {
        target = find_eligible_actor_at_tile_and_height(actor, (u16)tile_x, (u16)tile_y, actor->creature.ground_height);
        if (target != NULL) {
            ActorRecord *candidate = target;
            u8 target_kind = candidate->creature.species;
            if (target_kind < 1 || target_kind > MONSTER_MAXIMUM || target_kind == species) {
                target = NULL;
            }
        }
    }
    if (actor->tail.scratch.common.unk_AC.parts.mode < 2) {
        if (target == NULL) {
            target = (u8 *)(find_floor_item_at_tile_and_height(tile_x, tile_y, actor->creature.ground_height) + 1);
        } else {
            actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
            return TURN_CHOICE_SPECIAL;
        }
    }
    if (target == NULL) {
        goto check_room;
    }
return_ability:
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
    return TURN_CHOICE_SPECIAL;

check_room:
    if (sprite->room_index >= 0) {
        return TURN_CHOICE_MOVE;
    }
return_default:
    return default_action;
}
