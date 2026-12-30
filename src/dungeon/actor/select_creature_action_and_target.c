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
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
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

#include "dungeon/level/map_cell_flags.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/level/generation_cell.h"

enum {
    HEAL_EFFECT = 0x1E, /* SpellDefinition.status_effect_id */
    BOW_GUN_MAX_TILES = 10,
    DEPLOYED_FAMILIAR_SLOTS = 2,
    VOLCANO_BLOCKING_FLAGS = TILE_BLOCKED | TILE_OCCUPANT_COUNT_MASK |
                             TILE_HOVER_ONLY | TILE_MALICIOUS_LIGHT | TILE_HOLY_BEAM
};

/* For matching room indices, distance must be less than abs(limit). Positive limits apply
 * only in corridors. With different indices, only reachable neighbors qualify. */
enum {
    USES_ALL_TARGET_LIMIT = 4,
    ATTACKS_TARGET_LIMIT = -3,
    ORDINARY_TARGET_LIMIT = 2
};

/* Look up the actor on the tile immediately ahead of the creature's current facing. */
static __inline__ ActorRecord *find_forward_neighbor(ActorRecord *actor, SpriteFrameState *sprite,
                                                     u16 *dir_out) {
    u16 facing = FACING_DIRECTION(actor->creature.facing);

    *dir_out = facing;
    return find_eligible_actor_at_tile_and_height(actor,
                                                  (u16)(sprite->tile_x + dir_step_x[facing]),
                                                  (u16)(sprite->tile_y + dir_step_y[facing]),
                                                  actor->creature.ground_height);
}

/* Golem and Glacier both accept distances from two through eight tiles. */
static __inline__ s32 in_line_special_range(s16 distance) {
    return (u16)(distance - 2) < 7;
}

/* The first roll this turn uses the given divisor. Later checks reuse the result. */
static __inline__ s32 special_roll_won(ActorRecord *actor, s32 divisor) {
    roll_actor_flag_once(actor, divisor);
    return actor->action_state_flags & ACTION_ROLL_WON;
}

static __inline__ s16 queue_move(ActorRecord *actor) {
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_MOVE;
    return TURN_CHOICE_MOVE;
}

static __inline__ s16 queue_special(ActorRecord *actor) {
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
    return TURN_CHOICE_SPECIAL;
}

static __inline__ s16 queue_special_2(ActorRecord *actor) {
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL_2;
    return TURN_CHOICE_SPECIAL_2;
}

/* The last argument receives the rounding bit. */
static __inline__ u32 facing_to(SpriteFrameState *from, SpriteFrameState *to, u16 *flags) {
    return get_rounded_facing_and_rounding_flag(from->tile_x, from->tile_y,
                                                to->tile_x, to->tile_y, flags);
}

static __inline__ s16 queue_special_facing(ActorRecord *actor, SpriteFrameState *sprite,
                                           SpriteFrameState *target_pos, u16 *facing_flags) {
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
    actor->creature.facing = facing_to(sprite, target_pos, facing_flags);
    return TURN_CHOICE_SPECIAL;
}

static __inline__ void consume_floor_item_at_meat_tile(ActorRecord *actor, s16 tile_x, s16 tile_y) {
    s16 entry_index = find_floor_item_at_tile_and_height(tile_x, tile_y, actor->creature.ground_height);

    if (entry_index >= 0) {
        u8 max_mp;
        /* BUG: Eating adds no MP. This unsigned halfword cannot exceed 0xFFFF.
         * feed_actor_restore_mp adds MP_POINTS(10) for the same meat before it clamps. */
        s32 mp_fixed = *(u16 *)&actor->creature.mp_fraction;

        if (MP_FIXED_LIMIT < mp_fixed) {
            mp_fixed = MP_FIXED_MAX;
        }
        *(u16 *)&actor->creature.mp_fraction = mp_fixed;
        if (actor->creature.mp != 0) {
            actor->creature.state_flags &= ~ACTOR_MP_EMPTY;
        }
        max_mp = actor->creature.max_mp;
        if (max_mp < actor->creature.mp) {
            actor->creature.mp = max_mp;
            actor->creature.mp_fraction = MP_FRACTION_MAX;
        }
        /* BUG: Clearing an entry that the player has not selected leaves TILE_HAS_ITEM set, and the empty tile
         * still blocks items. remove_floor_items_at_tile clears the flag too. */
        clear_item_slot(&dungeon_ground_items[entry_index]);
    }
}

/* The orders read the places through primary_actor_record, the specials below through dungeon_player_actor:
 * the same player. */
static __inline__ ActorRecord *deployed_familiar(s32 ally_index) {
    return primary_actor_record->tail.player.familiars[ally_index];
}

static __inline__ s32 find_heal_slot(ActorRecord *actor, s16 *ability_slot) {
    *ability_slot = find_ability_slot_by_status_effect(actor, HEAL_EFFECT);
    return *ability_slot >= 0;
}

/* Familiar orders require the heal target to be strictly inside the spell's range. */
static __inline__ s32 in_healing_range(ActorRecord *actor, s16 *ability_slot,
                                       SpriteFrameState *from, SpriteFrameState *to) {
    return get_tile_chebyshev_distance(from, to) < (s16)get_ability_slot_range(actor, *ability_slot);
}

/* ability_slot receives the rounding bit once the slot is used. */
static __inline__ s16 queue_player_heal(ActorRecord *actor, SpriteFrameState *sprite,
                                        SpriteFrameState *player_sprite, s16 *ability_slot) {
    actor->creature.action_flags = (*ability_slot + TURN_ACTION_ABILITY_1) | ACTOR_ACTION_PENDING;
    actor->creature.facing = facing_to(sprite, player_sprite, ability_slot);
    actor->creature.target = primary_actor_record;
    return TURN_CHOICE_HEAL;
}

/* Stores the target, also when there is none. */
static __inline__ ActorRecord *choose_and_store_target(SpriteFrameState *sprite, ActorRecord *actor,
                                                       s32 limit) {
    ActorRecord *move_target = choose_nearest_target_actor(sprite, actor, limit);

    actor->creature.target = move_target;
    return move_target;
}

/* Pursue if no action is in reach or the order rules out the chosen spell (an action below minimum). */
static __inline__ s16 queue_familiar_action(ActorRecord *actor, s16 chosen_action, s32 minimum) {
    if (chosen_action < minimum) {
        return queue_move(actor);
    }
    actor->creature.action_flags = chosen_action | ACTOR_ACTION_PENDING;
    return TURN_CHOICE_ACT;
}

/* action_word receives the rounding bit once the action is queued. */
static __inline__ s16 queue_combined_attack(ActorRecord *actor, SpriteFrameState *sprite,
                                            s16 *action_word) {
    actor->creature.action_flags = *action_word | ACTOR_ACTION_PENDING;
    actor->creature.facing = facing_to(sprite, &reference_tile_object, action_word);
    return TURN_CHOICE_COMBINED;
}

static __inline__ s32 within_height_step(ActorRecord *actor, ActorRecord *target) {
    return abs(get_actor_height_difference(actor, target)) <= HEIGHT_STEP;
}

/* Scans on the present heading: the selector turns Golem only once the charge is chosen. The scan also sets
 * target_tile_x and _y: the tile of the target, the one behind the range when nobody is there, or negated values at a
 * blockage or the map edge. */
static __inline__ ActorRecord *find_golem_charge_target(ActorRecord *actor, SpriteFrameState *sprite,
                                                        s16 distance) {
    return scan_actor_along_heading(actor, sprite->tile_x, sprite->tile_y,
                                    actor->creature.facing, distance);
}

static __inline__ void choose_killer_get_serious(ActorRecord *actor) {
    u16 flags;

    roll_actor_flag_once(actor, 64);
    flags = actor->action_state_flags;
    if (flags & ACTION_ROLL_WON) {
        actor->action_state_flags = flags | KILLER_GET_SERIOUS_CHOSEN;
    } else {
        actor->action_state_flags = flags & ~KILLER_GET_SERIOUS_CHOSEN;
    }
}

/* Use room routing when available. In a corridor, turn away only at distance one. */
static __inline__ void choose_picket_escape_heading(ActorRecord *actor, SpriteFrameState *sprite) {
    if (sprite->room_index >= 0) {
        select_actor_route_target(sprite, actor->route_room, actor, &actor->action_state_flags);
    } else {
        SpriteFrameState *player = &reference_tile_object;

        if (get_tile_chebyshev_distance(sprite, player) == 1) {
            actor->creature.facing = facing_to(sprite, player, &actor->action_state_flags) + ANGLE_HALF_TURN;
        }
    }
}

static __inline__ s16 queue_garuda_abduction(ActorRecord *actor, SpriteFrameState *sprite,
                                             SpriteFrameState *target_pos, ActorRecord *abduct_target,
                                             u16 *facing_flags) {
    actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
    actor->tail.scratch.garuda.target = abduct_target;
    actor->creature.facing = facing_to(sprite, target_pos, facing_flags);
    return TURN_CHOICE_SPECIAL;
}

static __inline__ void choose_dreamin_hypnosis(ActorRecord *actor, SpriteFrameState *sprite,
                                               u16 *dir_out) {
    u16 flags;
    ActorRecord *neighbor;

    roll_actor_flag_once(actor, 2);
    flags = actor->action_state_flags;
    actor->action_state_flags = flags & ~DREAMIN_HYPNOSIS_CHOSEN;
    if (!(flags & ACTION_ROLL_WON)) {
        return;
    }
    neighbor = find_forward_neighbor(actor, sprite, dir_out);

    if (neighbor != NULL && check_entity_interaction_compatibility(actor, neighbor) &&
        !get_entity_effect_value(&neighbor->creature, STATUS_SLEEP)) {
        actor->action_state_flags |= DREAMIN_HYPNOSIS_CHOSEN;
    }
}

/* The tile ahead. */
static __inline__ void compute_manoeva_front_tile(ActorRecord *actor, SpriteFrameState *sprite,
                                                  u16 *direction, s16 *front_x, s16 *front_y) {
    u16 forward_dir = FACING_DIRECTION(actor->creature.facing);

    *direction = forward_dir;
    /* BYTES: The same three lines in the selector itself compile to other code. */
    *front_x = sprite->tile_x + dir_step_x[forward_dir];
    *front_y = sprite->tile_y + dir_step_y[forward_dir];
}

/* Check immediate needs before following familiar orders or trying a species special.
 * An ordinary target search handles turns left open by the species switch.
 * The return value describes the turn. A queued action has its own code in action_flags. */
s16 select_creature_action_and_target(ObjectPosition *unused_position, SpriteFrameState *sprite,
                                      ActorRecord *actor, s32 notice_range, s16 forget_range,
                                      s8 *route_room) {
    u8 species;
    s16 saved_notice_range;
    s16 item_x_or_probe_x;
    s16 item_y_or_probe_y;
    s16 slot_or_facing_flags; /* The heal slot, or the rounding flags of a facing. */
    u16 direction; /* Full angle for attacks, direction index for tile lookups. */
    s16 action_or_flags; /* An action code, rounding flags or Volcano tile flags. */
    u16 default_choice;
    s16 distance; /* to the player, a familiar or an egg, in tiles */
    s32 scan_index;
    ActorRecord *nearby_actor;
    void *actor_or_item; /* A neighbor or the one-based floor item index. */
    ActorRecord *target_actor;
    SpriteFrameState *target_pos;
    ActorRecord *combat_target;
    ActorRecord *ally;

    default_choice = TURN_CHOICE_MOVE;
    saved_notice_range = notice_range;
    actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
    /* Scripted scenes close path choice. Outside TURN_ACTORS_CHOOSE and TURN_ACTORS_DUE,
     * drain updates without MP or status ticks, clear the pending action and refresh awareness. */
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        update_actor_status_and_mp(actor);
        return TURN_CHOICE_BLOCKED;
    }
    if (actor->creature.mp == 0) {
        default_choice = TURN_CHOICE_WAIT;
        goto return_default;
    }

    /* The room search still runs for Weadog, which ignores the meat. */
    if (has_low_actor_mp(actor) &&
        find_nearest_floor_item_in_room(sprite, (ITEM_MEAT << 8) | ITEM_KIND_GOODS, &item_x_or_probe_x,
                                        &item_y_or_probe_y) &&
        actor->creature.species != MONSTER_WEADOG) {
        if (has_pending_actor_or_turn_action(actor)) {
            return TURN_CHOICE_BLOCKED;
        }
        if (item_x_or_probe_x == sprite->tile_x && item_y_or_probe_y == sprite->tile_y) {
            consume_floor_item_at_meat_tile(actor, item_x_or_probe_x, item_y_or_probe_y);
            return TURN_CHOICE_WAIT;
        }
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y, item_x_or_probe_x, item_y_or_probe_y, &slot_or_facing_flags);
        return queue_move(actor);
    }

    /* Losing track of the player can invalidate the route to the next room. */
    update_actor_proximity_flag(sprite, actor, saved_notice_range, forget_range, route_room);

    /* Sighted, unconfused allies follow the order selected by the player. */
    if ((actor->creature.state_flags & (ACTOR_BLIND | ACTOR_CONFUSED | ACTOR_PLAYER_SIDE)) == ACTOR_PLAYER_SIDE) {
        /* dungeon_player_actor and primary_actor_record both point to this player. */
        ActorRecord *player_anchor = &dungeon_player_actor->actor;
        u8 behavior = actor->creature.ai_mode;
        s32 ally_index;
        /* BYTES: A single action result merges the two different pursuit tests. */
        s32 uses_all_action = 0;
        s32 attack_action = 0;

        /* Override the order for one turn. USES_ALL already permits attacks. */
        if ((player_anchor->creature.state_flags & (ACTOR_PARALYZED | ACTOR_ASLEEP)) ||
            get_entity_effect_value(&player_anchor->creature, STATUS_FROG)) {
            if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE) && behavior != FAMILIAR_USES_ALL) {
                behavior = FAMILIAR_ATTACKS;
            }
        }

        switch (behavior) {
        /* Try a heal before attacking with a spell or a direct hit. */
        case FAMILIAR_USES_ALL:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0 &&
                find_heal_slot(actor, &slot_or_facing_flags)) {
                if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE) &&
                    in_healing_range(actor, &slot_or_facing_flags, sprite, &reference_tile_object) &&
                    check_scaled_value_threshold(&dungeon_player_actor->actor)) {
                    return queue_player_heal(actor, sprite, &reference_tile_object,
                                             &slot_or_facing_flags);
                }

                /* Then the familiars. Alternate the first one each turn. A caster healing itself keeps its facing.
                 * This search stands three times, once for each of the first three orders. */
                ally_index = g_dungeon_status.turn_counter & 1;
                for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS;
                     scan_index++, ally_index ^= 1) {
                    ally = deployed_familiar(ally_index);
                    if (ally == NULL) {
                        continue;
                    }
                    target_pos = NODE_HEADER(ally)->sprite;
                    if (!in_healing_range(actor, &slot_or_facing_flags, sprite, target_pos) ||
                        !check_scaled_value_threshold(deployed_familiar(ally_index))) {
                        continue;
                    }

                    actor->creature.action_flags =
                        (slot_or_facing_flags + TURN_ACTION_ABILITY_1) | ACTOR_ACTION_PENDING;
                    if (actor != deployed_familiar(ally_index)) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y, target_pos->tile_x, target_pos->tile_y,
                            &slot_or_facing_flags);
                    }
                    actor->creature.target = deployed_familiar(ally_index);
                    return TURN_CHOICE_HEAL;
                }
            }

            combat_target = choose_and_store_target(sprite, actor, USES_ALL_TARGET_LIMIT);
            if (combat_target != NULL) {
                s32 uses_all_result =
                    choose_usable_ability_or_attack(actor, combat_target, &direction, TURN_PREFER_ATTACK);

                action_or_flags = uses_all_result;
                actor->creature.facing = direction;
                uses_all_action = uses_all_result;
                return queue_familiar_action(actor, uses_all_action, 0);
            }
            break;

        /* When no heal is chosen, only a direct hit is used. A spell or no usable action becomes a move toward the target. */
        case FAMILIAR_ATTACKS:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0 &&
                find_heal_slot(actor, &slot_or_facing_flags)) {
                if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE) &&
                    in_healing_range(actor, &slot_or_facing_flags, sprite, &reference_tile_object) &&
                    check_scaled_value_threshold(primary_actor_record)) {
                    return queue_player_heal(actor, sprite, &reference_tile_object,
                                             &slot_or_facing_flags);
                }

                ally_index = g_dungeon_status.turn_counter & 1;
                for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS;
                     scan_index++, ally_index ^= 1) {
                    ally = deployed_familiar(ally_index);
                    if (ally == NULL) {
                        continue;
                    }
                    target_pos = NODE_HEADER(ally)->sprite;
                    if (!in_healing_range(actor, &slot_or_facing_flags, sprite, target_pos) ||
                        !check_scaled_value_threshold(deployed_familiar(ally_index))) {
                        continue;
                    }

                    actor->creature.action_flags =
                        (slot_or_facing_flags + TURN_ACTION_ABILITY_1) | ACTOR_ACTION_PENDING;
                    if (actor != deployed_familiar(ally_index)) {
                        actor->creature.facing = get_rounded_facing_and_rounding_flag(
                            sprite->tile_x, sprite->tile_y, target_pos->tile_x, target_pos->tile_y,
                            &slot_or_facing_flags);
                    }
                    actor->creature.target = deployed_familiar(ally_index);
                    return TURN_CHOICE_HEAL;
                }
            }

            combat_target = choose_and_store_target(sprite, actor, ATTACKS_TARGET_LIMIT);
            if (combat_target != NULL) {
                s32 attacks_result =
                    choose_usable_ability_or_attack(actor, combat_target, &direction, TURN_PREFER_ATTACK);

                action_or_flags = attacks_result;
                actor->creature.facing = direction;
                attack_action = attacks_result;
                return queue_familiar_action(actor, attack_action, TURN_ACTION_ABILITY_3 + 1);
            }
            break;

        /* The same heals, but the busy check waits until a heal is possible. A combined attack is also
         * chosen before that check. */
        case FAMILIAR_SUPPORTS:
            if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
                if (find_heal_slot(actor, &slot_or_facing_flags)) {
                    if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE) &&
                        in_healing_range(actor, &slot_or_facing_flags, sprite, &reference_tile_object) &&
                        check_scaled_value_threshold(primary_actor_record)) {
                        if (has_pending_actor_or_turn_action(actor)) {
                            return TURN_CHOICE_BLOCKED;
                        }
                        return queue_player_heal(actor, sprite, &reference_tile_object,
                                                 &slot_or_facing_flags);
                    }

                    ally_index = g_dungeon_status.turn_counter & 1;
                    for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS;
                         scan_index++, ally_index ^= 1) {
                        ally = deployed_familiar(ally_index);
                        if (ally == NULL) {
                            continue;
                        }
                        target_pos = NODE_HEADER(ally)->sprite;
                        if (!in_healing_range(actor, &slot_or_facing_flags, sprite, target_pos) ||
                            !check_scaled_value_threshold(deployed_familiar(ally_index))) {
                            continue;
                        }
                        if (has_pending_actor_or_turn_action(actor)) {
                            return TURN_CHOICE_BLOCKED;
                        }

                        actor->creature.action_flags =
                            (slot_or_facing_flags + TURN_ACTION_ABILITY_1) | ACTOR_ACTION_PENDING;
                        if (actor != deployed_familiar(ally_index)) {
                            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                                sprite->tile_x, sprite->tile_y, target_pos->tile_x, target_pos->tile_y,
                                &slot_or_facing_flags);
                        }
                        actor->creature.target = deployed_familiar(ally_index);
                        return TURN_CHOICE_HEAL;
                    }
                }

                if ((actor->creature.state_flags & ACTOR_PLAYER_AWARE) && !has_familiar_with_combined_action()) {
                    ActorRecord *player = primary_actor_record;

                    /* Join an unclaimed attack of the player, also when busy. The search returns a combined
                     * action code or -1. */
                    if (player->action_id == ACTOR_STATE_ATTACK && player->creature.target != NULL &&
                        !(player->creature.target->creature.property_flags & ACTOR_BASE_PLAYER_SIDE)) {
                        action_or_flags = select_highest_level_ability_choice(
                            actor, get_actor_and_equipment_elements(player->creature.target, ACTOR_ELEMENT_MASK,
                                                                    ELEMENTS_WITH_SHIELD));
                        if (action_or_flags >= 0) {
                            return queue_combined_attack(actor, sprite, &action_or_flags);
                        }
                    }
                }
            }
            if (has_pending_actor_or_turn_action(actor) == 0) {
                break;
            }
            return TURN_CHOICE_BLOCKED;

        /* Standing limits attacks to neighbors and changes the fallback to waiting. */
        case FAMILIAR_STANDS:
            if (has_pending_actor_or_turn_action(actor) != 0) {
                return TURN_CHOICE_BLOCKED;
            }
            combat_target = find_compatible_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
            default_choice = TURN_CHOICE_WAIT;
            actor->creature.target = combat_target;
            if (combat_target != NULL) {
                s32 action_code = choose_usable_ability_or_attack(actor, combat_target, &direction, TURN_PREFER_ATTACK);

                action_or_flags = action_code;
                if ((s16)action_code < 0) {
                    break;
                }
                actor->creature.action_flags = action_code | ACTOR_ACTION_PENDING;
                actor->creature.facing = direction;
                return TURN_CHOICE_ACT;
            }
            break;
        }

        /* FAMILIAR_FOLLOWS comes straight here. Support may check a second time. */
        if (has_pending_actor_or_turn_action(actor) == 0) {
            return default_choice;
        }
        return TURN_CHOICE_BLOCKED;
    }

    /* On the ordinary path, blindness and Holy Beam rooms bypass the remaining searches. */
    if (has_pending_actor_or_turn_action(actor) != 0) {
        return TURN_CHOICE_BLOCKED;
    }
    if (actor->creature.state_flags & ACTOR_BLIND) {
        return default_choice;
    }
    if (sprite->room_index >= 0 && (dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) {
        return default_choice;
    }

    /* Outside familiar orders a heal can only target its caster. */
    if (get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
        if (find_heal_slot(actor, &slot_or_facing_flags) && check_scaled_value_threshold(actor)) {
            actor->creature.target = actor;
            actor->creature.action_flags = (slot_or_facing_flags + TURN_ACTION_ABILITY_1) | ACTOR_ACTION_PENDING;
            return TURN_CHOICE_HEAL;
        }
    }

    /* A break leaves the ordinary target search to decide the turn. */
    switch (actor->creature.species) {

    case MONSTER_BALOON:
        if (!special_roll_won(actor, 16)) {
            break;
        }
        nearby_actor = find_forward_neighbor(actor, sprite, &direction);
        /* BUG: The neighbor is not tested for null, although the tile ahead can be empty. */
        if (nearby_actor->creature.species != MONSTER_PLAYER ||
            check_scaled_value_threshold(actor) == 0) {
            break;
        }
        return queue_special_2(actor);

    case MONSTER_TROLL: {
        SpriteFrameState *player_pos;

        if (actor->creature.carried_item.subtype != ITEM_BOW_GUN ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        player_pos = &reference_tile_object;
        if (get_tile_chebyshev_distance(player_pos, sprite) > BOW_GUN_MAX_TILES ||
            check_row_column_or_diagonal_alignment(sprite, player_pos) == 0 ||
            check_tile_path_clear(actor, &dungeon_player_actor->actor) == 0) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_ATTACK;
        actor->creature.facing = facing_to(sprite, player_pos, &action_or_flags);
        return TURN_CHOICE_ACT;
    }

    case MONSTER_GOLEM: {
        SpriteFrameState *player_pos;

        if (!special_roll_won(actor, 4) ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        player_pos = &reference_tile_object;
        distance = get_tile_chebyshev_distance(player_pos, sprite);
        if (!in_line_special_range(distance) ||
            !check_row_column_or_diagonal_alignment(sprite, player_pos) ||
            !within_height_step(actor, &dungeon_player_actor->actor)) {
            break;
        }

        target_actor = find_golem_charge_target(actor, sprite, distance);
        if (!check_entity_interaction_compatibility(actor, target_actor) ||
            !check_tile_path_clear(actor, target_actor) ||
            actor->tail.scratch.golem.charge_state) {
            break;
        }
        return queue_special_facing(actor, sprite, player_pos, &action_or_flags);
    }

    case MONSTER_TYRANT: {
        u16 tyrant_flags;

        roll_actor_flag_once(actor, 32);
        tyrant_flags = actor->action_state_flags;
        if (!(tyrant_flags & ACTION_ROLL_WON) ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE) ||
            (tyrant_flags & TYRANT_WILD)) {
            break;
        }
        return queue_special_facing(actor, sprite, &reference_tile_object, &action_or_flags);
    }

    case MONSTER_WEADOG:
        /* In a room, a familiar short on MP can prompt a meat throw. */
        if (!special_roll_won(actor, 32) ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE) ||
            sprite->room_index < 0) {
            break;
        }
        for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS; scan_index++) {
            ally = dungeon_player_actor->actor.tail.player.familiars[scan_index];
            if (ally != NULL && has_low_actor_mp(ally)) {
                return queue_special_facing(actor, sprite, &reference_tile_object, &action_or_flags);
            }
        }
        break;

    /* Garuda tests the two deployed familiars in order, protection against abduction last, and keeps the
     * chosen actor. */
    case MONSTER_GARUDA:
        if (!special_roll_won(actor, 16)) {
            break;
        }
        for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS; scan_index++) {
            ActorRecord *scan_target = dungeon_player_actor->actor.tail.player.familiars[scan_index];

            if (scan_target == NULL || !within_height_step(actor, scan_target) ||
                !check_actor_targetable(scan_target)) {
                continue;
            }
            target_pos = NODE_HEADER(scan_target)->sprite;
            distance = get_tile_chebyshev_distance(target_pos, sprite);
            if (distance != 1 || is_actor_abduct_proof(scan_target)) {
                continue;
            }
            return queue_garuda_abduction(actor, sprite, target_pos, scan_target, &action_or_flags);
        }
        break;

    /* Killer and Dreamin set flags for later and still try the ordinary target search. */
    case MONSTER_KILLER:
        choose_killer_get_serious(actor);
        break;

    case MONSTER_DREAMIN:
        choose_dreamin_hypnosis(actor, sprite, &direction);
        break;

    case MONSTER_STEALTH:
        /* The high half is 1 while Stealth is already unseen. */
        if (!special_roll_won(actor, 4) ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE) ||
            actor->action_data.halves.high != 0 ||
            (dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE)) {
            break;
        }
        return queue_special(actor);

    case MONSTER_ZU:
        if (!special_roll_won(actor, 2)) {
            break;
        }
        nearby_actor = find_forward_neighbor(actor, sprite, &direction);
        if (nearby_actor == NULL || !check_entity_interaction_compatibility(actor, nearby_actor) ||
            get_entity_effect_value(&nearby_actor->creature, STATUS_PARALYSIS)) {
            break;
        }
        return queue_special(actor);

    case MONSTER_MANDARA: {
        u16 mandara_flags;

        roll_actor_flag_once(actor, 16);
        mandara_flags = actor->action_state_flags;
        actor->action_state_flags = mandara_flags & ~MANDARA_SPIN_CHOSEN;
        if (!(mandara_flags & ACTION_ROLL_WON)) {
            break;
        }
        nearby_actor = find_forward_neighbor(actor, sprite, &direction);
        /* BYTES: Removing this shared null check changes the later Manoeva search. */
        actor_or_item = nearby_actor;
        if (actor_or_item == NULL || !check_entity_interaction_compatibility(actor, nearby_actor) ||
            get_entity_effect_value(&nearby_actor->creature, STATUS_CONFUSION)) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->action_state_flags |= MANDARA_SPIN_CHOSEN;
        return TURN_CHOICE_SPECIAL;
    }

    case MONSTER_PICKET:
        if (actor->creature.carried_item.kind == ITEM_KIND_NONE) {
            if (!special_roll_won(actor, 2)) {
                break;
            }
            nearby_actor = find_forward_neighbor(actor, sprite, &direction);
            if (nearby_actor != &dungeon_player_actor->actor) {
                break;
            }
            return queue_special(actor);
        }
        if (actor->creature.state_flags & (ACTOR_BLIND | ACTOR_CONFUSED)) {
            break;
        }
        /* With an item, flee instead of stealing again. */
        refresh_actor_proximity_state(actor);
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            return TURN_CHOICE_MOVE;
        }
        choose_picket_escape_heading(actor, sprite);
        return queue_move(actor);

    case MONSTER_VIPER:
        actor->action_state_flags &= ~VIPER_EGG_SEEN;
        if (actor->creature.carried_item.kind != ITEM_KIND_NONE ||
            !find_nearest_floor_item_in_room(sprite, ITEM_KIND_EGG, &item_x_or_probe_x, &item_y_or_probe_y)) {
            break;
        }

        /* Face the egg and save its tile. Distance is the larger absolute offset. */
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y, item_x_or_probe_x, item_y_or_probe_y, &actor->action_state_flags);
        actor->tail.scratch.viper_egg.tile_x = item_x_or_probe_x;
        actor->tail.scratch.viper_egg.tile_y = item_y_or_probe_y;
        actor->action_state_flags |= VIPER_EGG_SEEN;
        item_x_or_probe_x = abs(sprite->tile_x - item_x_or_probe_x);
        item_y_or_probe_y = abs(sprite->tile_y - item_y_or_probe_y);
        distance = item_x_or_probe_x;
        if (item_x_or_probe_x < item_y_or_probe_y) {
            distance = item_y_or_probe_y;
        }
        if (distance == 1) {
            return queue_special(actor);
        }
        return queue_move(actor);

    case MONSTER_NAPLASS:
        if (!special_roll_won(actor, 32)) {
            break;
        }
        return queue_special(actor);

    case MONSTER_U_BOAT:
        /* A surfaced U-Boat can dive. A submerged one can move off a shared tile. */
        if (get_tile_chebyshev_distance(sprite, &reference_tile_object) >= 2 &&
            !actor->tail.scratch.u_boat.submerged && special_roll_won(actor, 8)) {
            return queue_special_2(actor);
        }
        if (actor->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
            break;
        }
        nearby_actor = find_eligible_actor_at_tile_and_height(actor, sprite->tile_x, sprite->tile_y,
                                                              actor->creature.ground_height);
        if (nearby_actor == NULL) {
            break;
        }
        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            actor->creature.facing = facing_to(sprite, &reference_tile_object, &actor->action_state_flags);
        }
        return queue_move(actor);

    case MONSTER_GLACIER: {
        SpriteFrameState *player_pos;
        s16 height;

        if (!special_roll_won(actor, 4) ||
            !(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            break;
        }
        player_pos = &reference_tile_object;
        if (check_row_column_or_diagonal_alignment(sprite, player_pos) == 0) {
            break;
        }
        distance = get_tile_chebyshev_distance(player_pos, sprite);
        if (!in_line_special_range(distance)) {
            break;
        }

        /* Trace the line through the player's tile. Heights increase downward.
         * Only level ground and drops of at most one step are allowed. */
        height = actor->creature.ground_height;
        direction = FACING_DIRECTION(facing_to(sprite, player_pos, &action_or_flags));
        item_x_or_probe_x = sprite->tile_x;
        item_y_or_probe_y = sprite->tile_y;
        for (scan_index = 0; scan_index < distance; scan_index++) {
            s16 next_height;
            s16 step_direction = direction;

            item_x_or_probe_x += dir_step_x[step_direction];
            item_y_or_probe_y += dir_step_y[step_direction];
            if (is_position_blocked_or_without_floor(tile_origin(item_x_or_probe_x), tile_origin(item_y_or_probe_y),
                                                     height + HEIGHT_STEP) != 0) {
                break;
            }
            next_height = sample_terrain_surface_height(
                tile_center(item_x_or_probe_x), tile_center(item_y_or_probe_y), height - HEIGHT_STEP);
            if (next_height < height || next_height - height > HEIGHT_STEP) {
                break;
            }
            height = next_height;
        }
        if (scan_index != distance) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = direction << DIRECTION_SHIFT;
        return TURN_CHOICE_SPECIAL;
    }

    /* Blume tests the two deployed familiars too, but the brainwash check comes before the distance. */
    case MONSTER_BLUME:
        if (!special_roll_won(actor, 4)) {
            break;
        }
        for (scan_index = 0; scan_index < DEPLOYED_FAMILIAR_SLOTS; scan_index++) {
            ActorRecord *scan_target = dungeon_player_actor->actor.tail.player.familiars[scan_index];

            if (scan_target == NULL || !within_height_step(actor, scan_target) ||
                !check_actor_targetable(scan_target)) {
                continue;
            }
            target_actor = scan_target;
            if (get_entity_effect_value(&target_actor->creature, STATUS_BRAINWASH)) {
                continue;
            }
            target_pos = NODE_HEADER(scan_target)->sprite;
            distance = get_tile_chebyshev_distance(target_pos, sprite);
            if (distance != 1) {
                continue;
            }
            return queue_special_facing(actor, sprite, target_pos, &action_or_flags);
        }
        break;

    case MONSTER_SABER:
    case MONSTER_SNOWMAN:
        /* Both can break walls and rocks. */
        nearby_actor = find_adjacent_actor(actor, sprite->tile_x, sprite->tile_y);
        if (nearby_actor == NULL ||
            (u32)(nearby_actor->creature.species - MONSTER_WALL_OF_FIRE) > MONSTER_ROCK - MONSTER_WALL_OF_FIRE) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        target_pos = NODE_HEADER(nearby_actor)->sprite;
        actor->creature.facing = facing_to(sprite, target_pos, &action_or_flags);
        return TURN_CHOICE_SPECIAL;

    case MONSTER_NOISE:
        if (!special_roll_won(actor, 16)) {
            break;
        }
        nearby_actor = find_forward_neighbor(actor, sprite, &direction);
        if (nearby_actor == NULL ||
            !(nearby_actor->creature.property_flags & ACTOR_PARTY_MEMBER) ||
            nearby_actor == &dungeon_player_actor->actor) {
            break;
        }
        return queue_special(actor);

    case MONSTER_VOLCANO: {
        s16 *flags_out;
        SpriteFrameState *player_pos;

        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE) ||
            !special_roll_won(actor, 32)) {
            break;
        }
        /* Test one tile toward the player before checking the distance. */
        flags_out = &action_or_flags;
        player_pos = &reference_tile_object;
        direction = FACING_DIRECTION(facing_to(sprite, player_pos, flags_out));
        if (get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y,
                                                direction, flags_out) == CELL_KIND_EMPTY ||
            (action_or_flags & VOLCANO_BLOCKING_FLAGS) ||
            get_tile_chebyshev_distance(player_pos, sprite) != 2) {
            break;
        }
        actor->creature.action_flags = ACTOR_ACTION_PENDING | TURN_ACTION_SPECIAL;
        actor->creature.facing = direction << DIRECTION_SHIFT;
        return TURN_CHOICE_SPECIAL;
    }

    case MONSTER_CYCLONE: {
        s32 target_species;

        if (!special_roll_won(actor, 8)) {
            break;
        }
        nearby_actor = find_forward_neighbor(actor, sprite, &direction);
        target_actor = nearby_actor;
        if (target_actor == NULL ||
            !(target_actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
            break;
        }
        target_species = target_actor->creature.species;
        if (target_species == MONSTER_PLAYER ||
            get_entity_effect_value(&target_actor->creature, STATUS_PARALYSIS) != 0) {
            break;
        }
        return queue_special(actor);
    }

    case MONSTER_PULUNPA:
        /* The top byte is set at spawn for the variant that has the special action. */
        if (actor->action_data.bytes[3] && !actor->tail.scratch.pulunpa.recalled_slot_plus_one) {
            nearby_actor = find_forward_neighbor(actor, sprite, &direction);
            if (nearby_actor != NULL && nearby_actor == &dungeon_player_actor->actor) {
                return queue_special_facing(actor, sprite, &reference_tile_object, &action_or_flags);
            }
        }
        break;
    }

    /* Prefer an ability even at close range. Keep the chosen angle on a move as well. */
    combat_target = choose_and_store_target(sprite, actor, ORDINARY_TARGET_LIMIT);
    if (combat_target != NULL) {
        s32 chosen_action = choose_usable_ability_or_attack(actor, combat_target, &direction, TURN_PREFER_ABILITY);

        action_or_flags = chosen_action;
        actor->creature.facing = direction;
        if ((s16)chosen_action >= 0) {
            actor->creature.action_flags = chosen_action | ACTOR_ACTION_PENDING;
            return TURN_CHOICE_ACT;
        }
        return queue_move(actor);
    }

    /* With no target, only a Manoeva that is not a stand-in may try to copy what is ahead. */
    species = actor->creature.species;
    if (species != MONSTER_MANOEVA || (actor->creature.property_flags & ACTOR_STAND_IN)) {
        if (sprite->room_index >= 0) {
            return TURN_CHOICE_MOVE;
        }
        return default_choice;
    }

    /* Keep the tile ahead for the item search even when this mode skips the actor search. */
    compute_manoeva_front_tile(actor, sprite, &direction, &item_x_or_probe_x, &item_y_or_probe_y);
    actor_or_item = NULL;
    if (actor->tail.scratch.manoeva.transform_mode == MANOEVA_COPY_ACTOR_OR_ITEM) {
        actor_or_item = find_eligible_actor_at_tile_and_height(
            actor, (u16)item_x_or_probe_x, (u16)item_y_or_probe_y, actor->creature.ground_height);
        if (actor_or_item != NULL) {
            ActorRecord *candidate = actor_or_item;
            u8 candidate_species = candidate->creature.species;

            if (candidate_species == 0 || candidate_species > MONSTER_MAXIMUM || candidate_species == species) {
                actor_or_item = NULL;
            }
        }
    }

    /* Read the mode again after the actor search. Index zero must count as a match. */
    if (actor->tail.scratch.manoeva.transform_mode <= MANOEVA_COPY_ITEM_ONLY &&
        actor_or_item == NULL) {
        actor_or_item = (u8 *)(find_floor_item_at_tile_and_height(item_x_or_probe_x, item_y_or_probe_y,
                                                                  actor->creature.ground_height) +
                               1);
    }
    if (actor_or_item != NULL) {
        return queue_special(actor);
    }
    if (sprite->room_index >= 0) {
        return TURN_CHOICE_MOVE;
    }
return_default:
    return default_choice;
}
