#include "shared/dungeon_item_entries.h"
#include "dungeon/actor/actor_page.h"
#include "shared/object_node.h"
#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Select eligible actor abilities and entries, check tile clearance, and advance status timers. */
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/actor/object.h"
#include "shared/actor_action_flags.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/familiar_record.h"
#include "shared/item_ids.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"
#include "dungeon/level/generation_cell.h"

#define ABILITY_SCAN_START_MASK 3
#define ABILITY_USE_ROLL_MASK 3
#define ABILITY_REPEAT_ROLL_MASK 0xF
#define TARGET_TIE_ROLL_MASK 3

/* copy_species_name_to_actor copies a fixed block and limits the visible species name separately. */
enum SpeciesNameLayout {
    SPECIES_NAME_TERMINATOR_INDEX = 8, /* End the default name here even if the copied block contains more text */
    SPECIES_NAME_COPY_BYTES = 12, /* Copy this many bytes from the species name into the actor record */
};

/* Copy the species' name into the actor's name and cut it off after eight bytes. */
void copy_species_name_to_actor(ActorRecord *actor) {
    const char *species_name;

    species_name = monster_species_table[0][actor->creature.species].name;
    __builtin_memcpy(actor->creature.name, species_name, SPECIES_NAME_COPY_BYTES);
    actor->creature.name[SPECIES_NAME_TERMINATOR_INDEX] = 0;
}

/* Tells whether HP is at most max HP divided by (half the level, rounded down, plus two). */
s16 check_scaled_value_threshold(ActorRecord *actor) {
    return (actor->creature.max_hp / ((actor->creature.level >> 1) + 2)) >= actor->creature.hp;
}

/* Return the first of the three ability slots whose spell has this status effect, or -1. */
s32 find_ability_slot_by_status_effect(ActorRecord *actor, u8 status_effect_id) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ACTOR_ABILITY_COUNT; slot_index++) {
        if (actor->creature.abilities[slot_index].id != SPELL_NONE &&
            spell_definitions[actor->creature.abilities[slot_index].id].status_effect_id == status_effect_id) {
            return (s16)slot_index;
        }
    }
    return ABILITY_SLOT_NOT_FOUND;
}

/* Returns how many tiles the spell in an ability slot of the actor reaches. */
s32 get_ability_slot_range(ActorRecord *actor, s32 slot_index) {
    SpellDefinition *lookup_table = spell_definitions;
    return lookup_table[actor->creature.abilities[slot_index].id].range;
}

/* Computes a signed cyclic comparison score for two three-bit masks. */
s32 get_element_advantage(u16 left_mask, u16 right_mask) {
    u16 right_has_wind;
    s16 score;
    s16 left_bits;
    s32 masked_bit;

    score = 0;
    left_bits = left_mask;
    left_mask &= ACTOR_ELEMENT_FIRE;
    if (left_mask) {
        masked_bit = right_mask & ACTOR_ELEMENT_WIND;
        right_has_wind = masked_bit != 0;
        score = right_has_wind;
        masked_bit = right_mask & ACTOR_ELEMENT_WATER;
        if (masked_bit) {
            score = right_has_wind - 1;
        }
    }
    if (left_bits & ACTOR_ELEMENT_WATER) {
        masked_bit = right_mask & ACTOR_ELEMENT_FIRE;
        if (masked_bit) {
            score++;
        }
        masked_bit = right_mask & ACTOR_ELEMENT_WIND;
        if (masked_bit) {
            score--;
        }
    }
    masked_bit = left_bits & ACTOR_ELEMENT_WIND;
    if (!masked_bit) {
        return (s16)score;
    }
    masked_bit = right_mask & ACTOR_ELEMENT_WATER;
    if (masked_bit) {
        score++;
    }
    masked_bit = right_mask & ACTOR_ELEMENT_FIRE;
    if (masked_bit) {
        score--;
    }
    return (s16)score;
}

static __inline__ s32 position_delta_abs(u8 a, u8 b) {
    return __builtin_abs(a - b);
}

/* Return whether two positions share a row, column, or diagonal. */
s32 check_row_column_or_diagonal_alignment(SpriteFrameState *source_sprite, SpriteFrameState *target_sprite) {
    s32 aligned;
    s32 y_delta;
    s32 x_delta;

    x_delta = position_delta_abs(source_sprite->tile_x, target_sprite->tile_x);
    y_delta = position_delta_abs(source_sprite->tile_y, target_sprite->tile_y);

    aligned = 0;
    if ((x_delta == y_delta) || (x_delta == 0) || (y_delta == 0)) {
        aligned = 1;
    }
    return aligned;
}

/* Steps toward a target on a straight or diagonal line; returns 0 if a step in the source's facing direction is
 * blocked or has no floor (a cell without faces does not count), else 1. */
s32 check_tile_path_clear(ActorRecord *source, ActorRecord *target) {
    s32 step_y;
    s32 step_x;
    SpriteFrameState *source_pos;
    SpriteFrameState *target_pos;
    s32 source_facing;
    s32 tile_x;
    s32 tile_y;
    u16 height;
    s16 check_height;

    source_pos = NODE_HEADER(source)->sprite;
    target_pos = NODE_HEADER(target)->sprite;
    step_x = source_pos->tile_x - target_pos->tile_x;
    source_facing = (u16)source->creature.facing;
    if (step_x != 0) {
        if (step_x > 0) {
            step_x = 1;
        } else {
            step_x = -1;
        }
    }
    step_y = source_pos->tile_y - target_pos->tile_y;
    if (step_y != 0) {
        if (step_y > 0) {
            step_y = 1;
        } else {
            step_y = -1;
        }
    }
    tile_x = source_pos->tile_x;
    tile_y = source_pos->tile_y;
    height = source->creature.ground_height;

    while (tile_x != target_pos->tile_x ||
           tile_y != target_pos->tile_y) {
        s16 next_height;

        check_height = height;
        if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(tile_y), check_height,
                                                  source_facing) != 0) {
            return 0;
        }
        tile_x -= step_x;
        tile_y -= step_y;
        next_height = sample_terrain_surface_height(tile_center(tile_x),
                                                    tile_center(tile_y),
                                                    height - HEIGHT_STEP);
        if (next_height < check_height) {
            height = next_height;
        }
    }
    return 1;
}

/* Returns how many tiles a spell reaches. */
s32 get_spell_range(s16 spell_id) {
    SpellDefinition *entry = &spell_definitions[spell_id];
    return entry->range;
}

/* Selects a usable ability or adjacent attack and sets the angle toward the target. */
s32 choose_usable_ability_or_attack(ActorRecord *actor, ActorRecord *target, u16 *out_angle, s32 prefer_ability) {
    u16 rounding_or_tile_flags;
    s32 slots_checked;
    s16 selected_action;
    s16 best_score;
    s16 tiles_aligned;
    SpriteFrameState *caster_sprite;
    ActorRecord *self;
    SpriteFrameState *target_sprite;
    SpellDefinition *spell_def;
    s8 effect_id;
    s16 target_status_value;
    s16 ally_count_bits;
    s32 state_flags;
    s32 path_flags;
    s32 distance;
    s16 angle;
    s16 slot;
    s32 aim_kind;
    s16 steps;
    s16 x;
    s16 y;
    s32 score;
    s32 property_flags;
    s16 dir;

    selected_action = -1;
    best_score = -0x100;
    *out_angle = actor->creature.facing;
    self = actor;
    target_sprite = NODE_HEADER(target)->sprite;
    caster_sprite = NODE_HEADER(self)->sprite;
    if (abs(actor->creature.ground_height - target->creature.ground_height) >= ATTACK_HEIGHT_REACH) {
        return -1;
    }
    tiles_aligned = check_row_column_or_diagonal_alignment(caster_sprite, target_sprite);
    distance = get_tile_chebyshev_distance(target_sprite, caster_sprite);
    angle = get_rounded_facing_and_rounding_flag(caster_sprite->tile_x, caster_sprite->tile_y, target_sprite->tile_x,
                                                 target_sprite->tile_y, &rounding_or_tile_flags);
    *out_angle = angle;
    if (prefer_ability == TURN_PREFER_ATTACK && distance == 1) {
        if (check_diagonal_side_height(angle >> DIRECTION_SHIFT, caster_sprite->tile_x, caster_sprite->tile_y,
                                       actor->creature.ground_height - HEIGHT_STEP) != 0) {
            return TURN_ACTION_ATTACK;
        }
    }
    property_flags = actor->creature.property_flags;
    if (!(property_flags & ACTOR_ABILITY_ROLLED)) {
        actor->creature.property_flags = property_flags | ACTOR_ABILITY_ROLLED;
        if (get_tile_chebyshev_distance(&reference_tile_object, caster_sprite) < 0x11 &&
            ((actor->creature.property_flags & (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER)) ||
             !(self->action_state_flags & ACTION_ABILITY_WAS_ALLOWED) ||
             !(generate_random_value() & ABILITY_REPEAT_ROLL_MASK)) &&
            !(generate_random_value() & ABILITY_USE_ROLL_MASK) &&
            get_entity_effect_value(&actor->creature, STATUS_MAGIC_BIND) == 0) {
            self->action_state_flags |= ACTION_ABILITY_WAS_ALLOWED | ACTION_ABILITY_ALLOWED;
        } else {
            self->action_state_flags &= ~ACTION_ABILITY_ALLOWED;
        }
    }
    if (self->action_state_flags & ACTION_ABILITY_ALLOWED) {
        slot = g_dungeon_status.turn_counter & ABILITY_SCAN_START_MASK;
        for (slots_checked = 0; slots_checked < ACTOR_ABILITY_COUNT; slots_checked++, slot++) {
            if (slot == ACTOR_ABILITY_COUNT) {
                slot = 0;
            }
            if (actor->creature.abilities[slot].id == SPELL_NONE) {
                continue;
            }
            spell_def = &spell_definitions[actor->creature.abilities[slot].id];
            effect_id = spell_def->status_effect_id;
            if ((u32)effect_id >= STATUS_FIRE_PROTECT) {
                continue;
            }
            target_status_value = get_entity_effect_value(&target->creature, effect_id);
            if (target_status_value != 0) {
                continue;
            }
            if (spell_def->range < distance) {
                continue;
            }
            score = get_element_advantage(spell_def->element_flags, actor->creature.property_flags);
            if ((s16)score <= best_score) {
                continue;
            }
            aim_kind = spell_def->aim;
            if (aim_kind != SPELL_AIM_LINE) {
                if (aim_kind == SPELL_AIM_NONE || aim_kind >= SPELL_AIM_LIMIT) {
                    continue;
                }
            } else {
                if (tiles_aligned == 0) {
                    continue;
                }
                x = caster_sprite->tile_x;
                y = caster_sprite->tile_y;
                dir = (*out_angle >> DIRECTION_SHIFT) & DIRECTION_MASK;
                for (steps = 0; steps < distance; steps++) {
                    get_offset_map_cell_value_and_flags(x, y, dir, &rounding_or_tile_flags);
                    state_flags = actor->creature.state_flags;
                    if (!(state_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
                        path_flags = (s16)rounding_or_tile_flags;
                        if (state_flags & ACTOR_PLAYER_SIDE) {
                            ally_count_bits = path_flags & TILE_PLAYER_SIDE_COUNT_MASK;
                        } else {
                            ally_count_bits = path_flags & TILE_OTHER_SIDE_COUNT_MASK;
                        }
                        if (ally_count_bits != 0) {
                            break;
                        }
                    }
                    x += dir_step_x[dir];
                    y += dir_step_y[dir];
                }
                if (steps < distance) {
                    continue;
                }
            }
            best_score = score;
            selected_action = slot + TURN_ACTION_ABILITY_1;
        }
    }
    if (prefer_ability != TURN_PREFER_ATTACK && distance == 1) {
        if (check_diagonal_side_height((s16)*out_angle >> DIRECTION_SHIFT, caster_sprite->tile_x, caster_sprite->tile_y,
                                       actor->creature.ground_height - HEIGHT_STEP) != 0) {
            if (selected_action < 0) {
                selected_action = TURN_ACTION_ATTACK;
            }
        }
    }
    return selected_action;
}

/* Keep the player and the best other eligible target separately. With matching room indices, a candidate
 * must beat the current nonplayer distance limit. Save the first reachable neighbor with a different room
 * index at distance one and stop, even if that ties an earlier target. Return the nearer target or NULL
 * if neither qualifies. Among saved ties, the player wins if the other has ACTOR_MP_EMPTY or
 * if (turn_random + candidate->creature.town_monster_slot) & 3 is zero. This one-in-four
 * test reuses the player's random value for the turn and the candidate at loop exit. */
ActorRecord *choose_nearest_target_actor(SpriteFrameState *sprite, ActorRecord *actor, s32 score_limit) {
    ActorRecord *candidate;
    ActorRecord *base;
    ActorRecord *best;
    ActorRecord *player_candidate;
    s16 special_score;
    s16 best_score;
    SpriteFrameState *candidate_sprite;
    ObjectNodeHeader *next_link;
    s16 score;
    s32 special_cmp;
    s32 best_cmp;

    candidate = actor;
    best = NULL;
    player_candidate = best;
    special_score = 0x100;
    base = candidate;

    if ((s16)score_limit < 0) {
        best_score = -score_limit;
    } else {
        best_score = 0x100;
        if (sprite->room_index < 0) {
            best_score = score_limit;
        }
    }

    next_link = candidate->creature.next_actor_header;
    candidate = NODE_BODY(next_link);
    while (candidate != base) {
        ObjectNodeHeader *entry_link;
        if (check_entity_interaction_compatibility(base, candidate) != 0 &&
            check_actor_targetable(candidate) != 0) {
            candidate_sprite = NODE_HEADER(candidate)->sprite;
            if (sprite->room_index == candidate_sprite->room_index) {
                score = get_tile_chebyshev_distance(candidate_sprite, sprite);
                if (score < best_score) {
                    if (candidate == &dungeon_player_actor->actor) {
                        player_candidate = candidate;
                        special_score = score;
                    } else {
                        best = candidate;
                        best_score = score;
                    }
                }
            } else if (can_reach_adjacent_tile_at_height(sprite->tile_x,
                                                         sprite->tile_y,
                                                         base->creature.ground_height,
                                                         candidate_sprite->tile_x,
                                                         candidate_sprite->tile_y,
                                                         candidate->creature.ground_height) != 0) {
                if (candidate == &dungeon_player_actor->actor) {
                    player_candidate = candidate;
                    special_score = 1;
                } else {
                    best = candidate;
                    best_score = 1;
                }
                break;
            }
        }
        entry_link = candidate->creature.next_actor_header;
        candidate = NODE_BODY(entry_link);
    }

    if (player_candidate == NULL) {
        return best;
    }
    if (best == NULL) {
        best = player_candidate;
    } else {
        special_cmp = special_score;
        best_cmp = best_score;
        if (special_cmp == best_cmp) {
            if (best->creature.state_flags & ACTOR_MP_EMPTY) {
                best = player_candidate;
            } else if (!((dungeon_player_actor->turn_random + candidate->creature.town_monster_slot) &
                         TARGET_TIE_ROLL_MASK)) {
                best = player_candidate;
            }
        } else if (special_cmp < best_cmp) {
            best = player_candidate;
        }
    }
    return best;
}

/* Finds the first targetable actor in the room of tile (x, y) or within one tile of it, or returns NULL. */
ActorRecord *find_next_actor_in_room_or_adjacent(s32 x, s32 y, ActorRecord *end, ActorRecord *owner) {
    s32 search_room;
    s16 room_index;
    s32 target_x;
    ActorRecord *current;
    SpriteFrameState *current_sprite;
    s32 distance;
    s32 radius;
    s32 target_y;

    room_index = find_active_room_at_tile((u16)x, (u16)y);
    current = NODE_BODY(owner->creature.next_actor_header);
    if (current != end) {
        search_room = room_index;
        target_x = (s16)x;
        radius = 1;
        target_y = (s16)y;
        do {
            if (check_actor_targetable(current) != 0) {
                current_sprite = NODE_HEADER(current)->sprite;
                if (search_room == current_sprite->room_index && search_room >= 0) {
                    return current;
                }
                distance = target_x - current_sprite->tile_x;
                if (distance < 0) {
                    distance = -distance;
                }
                if (radius >= distance) {
                    distance = target_y - current_sprite->tile_y;
                    if (distance < 0) {
                        distance = -distance;
                    }
                    if (radius >= distance) {
                        return current;
                    }
                }
            }
            current = NODE_BODY(current->creature.next_actor_header);
        } while (current != end);
    }
    return NULL;
}

/* Returns 1 when either familiar has a pending combined action. */
s16 has_familiar_with_combined_action(void) {
    s32 index;
    s32 result;
    u16 action_flags;
    ActorRecord *familiar;

    for (index = COLLAR_SLOT_RED; index <= COLLAR_SLOT_BLUE; index++) {
        familiar = primary_actor_record->tail.player.familiars[index];
        if ((familiar != NULL) &&
            (action_flags = familiar->creature.action_flags, (action_flags & ACTOR_ACTION_PENDING) != 0) &&
            ((u32)((action_flags & ACTOR_ACTION_CODE_MASK) - TURN_ACTION_COMBINED_1) < 3U)) {
            result = 1;
            return result;
        }
    }

    result = 0;
    return result;
}

/* Picks the actor's ability with the highest effective level, ties by element advantage over element_mask. Returns
 * its action code, 5 to 7, or -1. */
s16 select_highest_level_ability_choice(ActorRecord *actor, u16 element_mask) {
    s16 selected_action;
    s16 best_score;
    s16 best_level;
    s32 count;
    s16 index;
    s16 effective_level;
    s16 score;

    selected_action = -1;
    best_score = -4;
    best_level = 0;
    count = 0;
    index = g_dungeon_status.turn_counter & ABILITY_SCAN_START_MASK;
    do {
        if (index == ACTOR_ABILITY_COUNT) {
            index = 0;
        }
        if (actor->creature.abilities[index].id != SPELL_NONE) {
            effective_level = actor->creature.abilities[index].effective_level;
            score = get_element_advantage(spell_definitions[actor->creature.abilities[index].id].element_flags,
                                          element_mask);
            if (best_level < effective_level) {
                best_level = effective_level;
                selected_action = index + TURN_ACTION_COMBINED_1;
                best_score = score;
            } else if (best_level == effective_level) {
                if (best_score < score) {
                    best_score = score;
                    selected_action = index + TURN_ACTION_COMBINED_1;
                }
            }
            count++;
        } else {
            count++;
        }
        index++;
    } while (count < ACTOR_ABILITY_COUNT);
    return selected_action;
}

/* Tells whether the actor may be targeted: it has HP left, is free and occupies its tile, and one on the
 * player's side does not stand on a holy beam tile. */
s16 check_actor_targetable(ActorRecord *actor) {
    u16 tile_flags;
    SpriteFrameState *sprite;

    if ((actor->creature.hp + actor->creature.hp_delta) > 0) {
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            sprite = NODE_HEADER(actor)->sprite;
            get_offset_map_cell_value_and_flags(sprite->tile_x - 1,
                                                sprite->tile_y, MAP_DIR_POS_X, &tile_flags);
            if (tile_flags & TILE_HOLY_BEAM) {
                return 0;
            }
        }
        if (!(actor->creature.state_flags & (ACTOR_UNAVAILABLE | ACTOR_LIFTED | ACTOR_THROW_ACTIVE))) {
            return get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY) == 0;
        }
        return 0;
    }
    return 0;
}

/* find_familiar_slot_index returns a saved familiar index or a failure marker. */
#define FAMILIAR_SLOT_NOT_FOUND (-1) /* No carried familiar entry points to this actor */

/* Finds the familiar slot referenced by a type-19 inventory record, or returns -1. */
s32 find_familiar_slot_index(ActorRecord *target) {
    s32 recordIndex;
    s32 requiredRecordType;
    void **slotTable;
    DungeonItemEntry *record;
    s32 slotIndex;

    recordIndex = 0;
    requiredRecordType = ITEM_KIND_FAMILIAR;
    slotTable = familiar_record_slots;
    record = GAME_STATE->items;
    while (recordIndex < CARRIED_ITEM_COUNT) {
        if (record->kind == requiredRecordType) {
            slotIndex = record->flags & FAMILIAR_RECORD_MASK;
            if (slotTable[slotIndex] == target) {
                return slotIndex;
            }
        }
        recordIndex++;
        record++;
    }
    return FAMILIAR_SLOT_NOT_FOUND;
}

/* Selects for the player what lies on the tile: a floor marker, else a floor object (nothing if it is one that
 * stays hidden), else a ground item. */
void select_floor_entry_under_player(SpriteFrameState *sprite, ActorRecord *actor) {
    s16 lookup_code;
    ActorRecord *owner;
    u32 map_index_bits, floor_index_bits;
    DungeonItemEntry *map_base;
    s16 floor_index, map_index;
    DungeonItemEntry *floor_entry;
    DungeonItemEntry *floor_base;
    DungeonItemEntry *map_entry;

    lookup_code = get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y);
    if (lookup_code != FLOOR_MARKER_NONE) {
        *(s16 *)&temporary_item_record = lookup_code | (ITEM_KIND_ELEVATOR << ITEM_KIND_SHIFT);
        ((PlayerRecord *)primary_actor_record)->selected_floor_entry = NULL;
        return;
    } else {
        map_index_bits = find_entry_at_tile_coordinates(sprite->tile_x, sprite->tile_y, actor->creature.ground_height)
                         << 16;
        map_index = map_index_bits >> 16;
        if (map_index >= 0) {
            map_base = floor_objects;
            map_entry = map_base + map_index;
            if (!(map_entry->flags & TRAP_STAYS_HIDDEN)) {
                *(u32 *)&temporary_item_record = *(u32 *)map_entry;
                ((PlayerRecord *)primary_actor_record)->selected_floor_entry = map_entry;
                return;
            }
            ((PlayerRecord *)primary_actor_record)->selected_floor_entry = NULL;
            return;
        }

        floor_index_bits =
            find_floor_item_at_tile_and_height(sprite->tile_x, sprite->tile_y, actor->creature.ground_height) << 16;
        floor_index = floor_index_bits >> 16;
        if (floor_index >= 0) {
            floor_base = dungeon_ground_items;
            floor_entry = &floor_base[floor_index];
            *(u32 *)&temporary_item_record = *(u32 *)floor_entry;
            ((PlayerRecord *)primary_actor_record)->selected_floor_entry = floor_entry;
            return;
        }

        owner = primary_actor_record;
        CLEAR_ITEM_ENTRY(&temporary_item_record);
    }
    ((PlayerRecord *)owner)->selected_floor_entry = NULL;
}

/* Return the temporary record unchanged for an elevator or higher kind. For lower kinds return the selected entry if present, otherwise clear and return the temporary record. */
DungeonItemEntry *get_selected_item_data(void) {
    DungeonItemEntry *stored_data;

    if (temporary_item_record.kind < ITEM_KIND_ELEVATOR) {
        stored_data = ((PlayerRecord *)primary_actor_record)->selected_floor_entry;
        if (stored_data != NULL) {
            return stored_data;
        }
        CLEAR_ITEM_ENTRY(&temporary_item_record);
    }
    return &temporary_item_record;
}

/*
 * Scans up to four floor-marker entries for the key pair and returns its value, stopping with zero
 * at the first value below two or on no match.
 */
s16 get_floor_marker_kind_at_tile(s16 tile_x, s16 tile_y) {
    s32 entryIndex;
    s16 marker_kind;

    for (entryIndex = 0; entryIndex < 4; entryIndex++) {
        marker_kind = dungeon_floor_marker_entries[entryIndex].kind;
        if (marker_kind < FLOOR_MARKER_ELEVATOR) {
            return FLOOR_MARKER_NONE;
        }
        if ((tile_x == dungeon_floor_marker_entries[entryIndex].x) &&
            (tile_y == dungeon_floor_marker_entries[entryIndex].y)) {
            return marker_kind;
        }
    }
    return FLOOR_MARKER_NONE;
}

/* Returns 1 if the next tile in the direction has a map face and is blocked or has no floor there; otherwise returns
 * 0. */
s16 is_next_tile_blocked_or_without_floor(u16 x, u16 y, s16 height, s16 direction_bits) {
    s16 flags_or_height;
    u16 offset_cell_x;
    u16 offset_cell_y;
    s32 cell_x;
    s32 cell_y;
    s32 direction;

    cell_x = x >> TILE_SHIFT;
    cell_y = y >> TILE_SHIFT;
    direction = (direction_bits >> DIRECTION_SHIFT) & DIRECTION_MASK;
    if (get_offset_map_cell_value_and_flags(cell_x, cell_y, direction, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }
    if (flags_or_height & TILE_BLOCKED) {
        return 1;
    }

    offset_cell_x = dir_step_x[direction] + cell_x;
    offset_cell_y = dir_step_y[direction] + cell_y;
    flags_or_height = sample_terrain_surface_height(tile_center(offset_cell_x), tile_center(offset_cell_y),
                                                    height - HEIGHT_STEP);
    return flags_or_height > TERRAIN_NO_FLOOR;
}

/* Returns 1 if the tile at this position is blocked or has no floor for z, else 0; a map cell without a face gives
 * 0. */
s16 is_position_blocked_or_without_floor(u16 x, u16 y, s16 z) {
    s16 flags_or_height;
    u16 grid_x;
    u16 grid_y;

    grid_x = x >> TILE_SHIFT;
    grid_y = y >> TILE_SHIFT;
    if (get_offset_map_cell_value_and_flags(grid_x - 1, grid_y, MAP_DIR_POS_X, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }
    if (flags_or_height & TILE_BLOCKED) {
        return 1;
    }

    flags_or_height = sample_terrain_surface_height(tile_center(grid_x), tile_center(grid_y), z - HEIGHT_STEP);
    return flags_or_height > TERRAIN_NO_FLOOR;
}

/* Checks whether the selected neighbor has a sampled height above 512. An effect that has a target passes everything. */
s16 check_enabled_neighbor_height(s32 world_x, s32 world_y, s16 world_z, u32 direction, ActorRecord *target) {
    u16 flags_or_height;
    u16 x_offset;
    u16 y_offset;
    u32 tile_x;
    s32 tile_y;
    u32 shifted_sector;
    s32 sector_arg;
    s32 call_x;
    u32 call_y;
    u16 sector;
    s16 height;
    s32 sample_z;
    u16 neighbor_x;
    u16 neighbor_y;

    tile_x = (u32)(world_x & 0xFFFF) >> TILE_SHIFT;
    tile_y = (u32)(world_y & 0xFFFF) >> TILE_SHIFT;
    shifted_sector = direction >> DIRECTION_SHIFT;
    sector_arg = shifted_sector & DIRECTION_MASK;

    if (target != NULL) {
        return 0;
    }
    call_x = tile_x;
    call_y = tile_y;
    sector = sector_arg;
    if (get_offset_map_cell_value_and_flags(call_x, call_y, sector_arg, &flags_or_height) == CELL_KIND_EMPTY) {
        return 0;
    }

    sample_z = (s16)(world_z - HEIGHT_STEP);
    x_offset = dir_step_x[sector];
    y_offset = dir_step_y[sector];
    neighbor_x = x_offset + tile_x;
    neighbor_y = y_offset + tile_y;
    height = sample_terrain_surface_height(tile_center(neighbor_x), tile_center(neighbor_y), sample_z);
    flags_or_height = height;
    return height > TERRAIN_NO_FLOOR;
}

/* With no target, return 1 if the tile has a map face but neither its centre nor the second probe finds a floor,
 * else 0. Along each axis where the point is 22 units or more off centre, the second probe lies one tile further to
 * that side. */
s16 is_over_floor_gap_without_target(u16 x, u16 y, s32 z, ActorRecord *target) {
    s16 flags_or_height;
    s16 center_result;
    s32 center_delta;
    s32 x_distance;
    u32 center_x_or_no_floor;
    s16 source_z;
    u32 center_y;
    u16 start_y;
    u16 start_x;
    s32 x_offset;
    s32 x_step;
    s32 y_offset;
    u32 probe_x;
    u32 probe_y;
    u32 cell;
    u32 cell_y;
    u32 tile_center_y;

    source_z = z;
    if (target == NULL) {
        cell = x >> TILE_SHIFT;
        probe_x = cell - 1;
        cell_y = y >> TILE_SHIFT;
        start_x = cell;
        start_y = cell_y;
        if (get_offset_map_cell_value_and_flags(probe_x, cell_y, MAP_DIR_POS_X, &flags_or_height) != CELL_KIND_EMPTY) {
            center_x_or_no_floor = tile_center(start_x);
            probe_x = center_x_or_no_floor & HALF_TILE_COORD_MASK;
            tile_center_y = tile_center(start_y);
            probe_y = tile_center_y & HALF_TILE_COORD_MASK;
            center_y = tile_center_y;
            center_result = sample_terrain_surface_height(probe_x, probe_y, z - HEIGHT_STEP);
            flags_or_height = center_result;
            z = center_x_or_no_floor;
            if (center_result > TERRAIN_NO_FLOOR) {
                center_delta = (s16)(center_x_or_no_floor - x);
                x_distance = (s16)center_delta;
                if (center_delta < 0) {
                    x_distance = 0 - x_distance;
                }
                x_offset = 0;
                if (x_distance >= 22) {
                    x_step = TILE_SIZE;
                    if (center_delta > 0) {
                        x_step = -TILE_SIZE;
                    }
                    x_offset = x_step;
                }
                center_delta = (s16)(center_y - y);
                y_offset = (s16)center_delta;
                if (center_delta < 0) {
                    y_offset = 0 - y_offset;
                }
                if (y_offset >= 22) {
                    y_offset = TILE_SIZE;
                    if (center_delta > 0) {
                        y_offset = -TILE_SIZE;
                    }
                } else {
                    y_offset = 0;
                }
                flags_or_height = sample_terrain_surface_height((z + x_offset) & 0xFFFF, (center_y + y_offset) & 0xFFFF,
                                                                source_z - HEIGHT_STEP);
                center_x_or_no_floor = flags_or_height > TERRAIN_NO_FLOOR;
                return center_x_or_no_floor;
            }
        }
    }
    return 0;
}

/* The signed status timer determines whether a new value cancels an existing effect. */
#define STATUS_VALUE_SIGN_BIT 0x80 /* Detect a change of sign that clears the matching status */

/* Renews a status in the four slots, or clears it if the timer is zero or of opposite sign. A status not yet there
 * is added with any value, zero too. Newly added sleep and paralysis end each other. With no free slot, the lowest
 * status id is dropped if the new id is lower still. Returns the slot, or -1 if nothing was stored. */
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 timer) {
    s16 min_id;
    s32 i;
    s32 status_type;

    min_id = 0x100;
    for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
        if (owner->creature.status[i].type == id) {
            if ((((u8)timer ^ (u8)owner->creature.status[i].timer) & STATUS_VALUE_SIGN_BIT) || timer == 0) {
                end_actor_status_effect(owner, owner->creature.status[i].type);
                owner->creature.status[i].type = STATUS_NONE;
                owner->creature.status[i].timer = 0;
            } else {
                owner->creature.status[i].timer = timer;
            }
            apply_actor_status_effect(owner, id);
            return i;
        }
    }
    for (i = ACTOR_LAST_STATUS_SLOT; i >= 0; i--) {
        status_type = owner->creature.status[i].type;
        if (status_type == STATUS_NONE) {
            if (id == STATUS_SLEEP) {
                end_actor_status_effects(owner, STATUS_PARALYSIS);
            } else if (id == STATUS_PARALYSIS) {
                end_actor_status_effects(owner, STATUS_SLEEP);
            }
            owner->creature.status[i].type = id;
            owner->creature.status[i].timer = timer;
            apply_actor_status_effect(owner, id);
            return i;
        }
        if (status_type < min_id) {
            min_id = status_type;
        }
    }
    if (min_id > id) {
        end_actor_status_effects(owner, min_id);
        return set_or_clear_actor_status_slot(owner, id, timer);
    }
    return -1;
}

/* Return whether any of the four spaced status bytes is zero. */
s32 has_empty_status_slot(ActorRecord *actor) {
    s32 status_index;

    for (status_index = ACTOR_LAST_STATUS_SLOT; status_index >= 0; status_index--) {
        if (actor->creature.status[status_index].type == STATUS_NONE) {
            return 1;
        }
    }
    return 0;
}

/* Run the four statuses for a turn: poison does its damage, and timed statuses count toward zero and end there. */
void advance_status_timers(ActorRecord *actor) {
    s32 slot_index;
    s8 status;
    s8 duration;
    s8 expired_status;
    for (slot_index = ACTOR_LAST_STATUS_SLOT; slot_index >= 0; slot_index--) {
        status = actor->creature.status[slot_index].type;
        if (status != STATUS_NONE) {
            if (status == STATUS_POISON) {
                apply_poison_damage(actor, NODE_HEADER(actor)->position);
            }
            duration = actor->creature.status[slot_index].timer;
            if (duration != 0) {
                if (duration > 0) {
                    actor->creature.status[slot_index].timer--;
                } else if (duration < 0) {
                    actor->creature.status[slot_index].timer++;
                }
                if (actor->creature.status[slot_index].timer == 0) {
                    expired_status = actor->creature.status[slot_index].type;
                    actor->creature.status[slot_index].type = STATUS_NONE;
                    end_actor_status_effect(actor, expired_status);
                }
            }
        }
    }
}
