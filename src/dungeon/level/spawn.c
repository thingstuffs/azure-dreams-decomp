#include "dungeon/level/tile.h"
#include "dungeon/actor/effect/effect.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/item/category.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/level/tile_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/game_state.h"
/* Floor item selection and placement, saved monster restoration, traps, and floor label sprites. */
#include "shared/object_node.h"
#include "dungeon/level/spawn.h"
#include "engine/util.h"
#include "shared/item_ids.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/system/util.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/object.h"
#include "engine/runtime.h"

/* Searches all 64 ground-item slots for a nonempty item at X/Y, excluding the supplied slot. */
s32 is_floor_item_tile_occupied(s32 excluded_slot, s16 x, s16 y)
{
    s32 slot;

    for (slot = 0; slot < 64; slot++) {
        if ((excluded_slot != slot) &&
            (dungeon_ground_items[slot].kind != ITEM_KIND_NONE) &&
            (dungeon_ground_item_positions[slot].x == x) &&
            (dungeon_ground_item_positions[slot].y == y)) {
            return 1;
        }
    }
    return 0;
}

/* Restores loaded item tiles or places random floor items, applies special drops, and sets their heights. */
void populate_floor_item_records(void)
{
    u8 tile_x;
    u8 tile_y;
    u8 item_category;
    u8 item_subtype;
    s32 slot;
    s32 found_status;
    s16 fruit_pending;
    s16 egg_pending;
    s32 slot_limit;
    s32 empty_slot;

    if (floor_loaded_content_flags[0] & 2) {
        for (slot = 0; slot < 0x40; slot++) {
            if (dungeon_ground_items[slot].subtype != 0) {
                cycle_map_cell_flags(dungeon_ground_item_positions[slot].x,
                    dungeon_ground_item_positions[slot].y, TILE_HAS_ITEM);
            }
        }
        return;
    }

    GAME_STATE->egg_counter = GAME_STATE->egg_counter_saved;
    GAME_STATE->fruit_counter = GAME_STATE->fruit_counter_saved;
    floor_special_item_selected[0] = 0;
    GAME_STATE->egg_counter += (generate_random_value() & 3) + 0x33;
    GAME_STATE->fruit_counter += (generate_random_value() & 3) + 0x33;

    if (floor_generation_state.room_count == 1) {
        slot_limit = (generate_random_value() & 7) + 8;
    } else {
        slot_limit = floor_generation_state.room_count / 2 + (generate_random_value() & 3);
    }

    fruit_pending = 0;
    if ((generate_random_value() & 3) == 0) {
        fruit_pending = (s16)GAME_STATE->fruit_counter >= 0x101;
    }
    egg_pending = 0;
    if ((generate_random_value() & 3) == 0) {
        egg_pending = (s16)GAME_STATE->egg_counter >= 0x101;
    }

    if (GAME_STATE->dungeon_mode_state == 0 && count_matching_packed_entity_keys(6, 3) < 2
        && (generate_random_value() & 3) == 0) {
        empty_slot = (s16)find_first_empty_floor_item_slot();
        if (empty_slot >= 0) {
            do {
                do {
                } while ((s16)select_dungeon_spawn_tile(&tile_x, &tile_y) < 0);
            } while (is_floor_item_tile_occupied(empty_slot, tile_x, tile_y) != 0);

            *(s32 *)&dungeon_ground_items[empty_slot] = 0x603;
            dungeon_ground_item_positions[empty_slot].x = tile_x;
            dungeon_ground_item_positions[empty_slot].y = tile_y;
            cycle_map_cell_flags(dungeon_ground_item_positions[empty_slot].x,
                dungeon_ground_item_positions[empty_slot].y, TILE_HAS_ITEM);
        }
    }

    for (slot = 0; slot < 0x40; slot++) {
        if (dungeon_ground_items[slot].kind == ITEM_KIND_NONE) {
            if (slot >= slot_limit) {
                break;
            }

            found_status = select_floor_item_with_special_overrides(&item_category, &item_subtype, 0, 0);
            if (found_status == 0 && item_category == ITEM_KIND_NONE) {
                continue;
            }
            if (found_status == 0) {
                if (fruit_pending != 0) {
                    item_subtype = ((generate_random_value() & 0xF) == 0) ? ITEM_BIG_PITA_FRUIT : ITEM_PITA_FRUIT;
                    fruit_pending = 0;
                    item_category = ITEM_KIND_FRUIT;
                    GAME_STATE->fruit_counter &= 0xF;
                } else if (egg_pending != 0) {
                    item_category = ITEM_KIND_EGG;
                    item_subtype = floor_species_pool[generate_random_value() & 0x1F];
                    if ((item_category_groups[ITEM_KIND_EGG].records.full[item_subtype].flags & 0x10) != 0 &&
                        (item_category_groups[ITEM_KIND_FAMILIAR].records.full[item_subtype].flags & 0x80) != 0 &&
                        item_subtype >= 2) {
                        item_subtype++;
                    }
                    egg_pending = 0;
                    GAME_STATE->egg_counter &= 0x3F;
                }
            }

            dungeon_ground_items[slot].kind = item_category;
            dungeon_ground_items[slot].subtype = item_subtype;
            init_random_floor_item_parameters(&dungeon_ground_items[slot]);

            do {
            } while ((s16)select_dungeon_spawn_tile(&tile_x, &tile_y) < 0);

            if (is_floor_item_tile_occupied(slot, tile_x, tile_y) != 0) {
                dungeon_ground_items[slot].kind = ITEM_KIND_NONE;
                continue;
            }
            dungeon_ground_item_positions[slot].x = tile_x;
            dungeon_ground_item_positions[slot].y = tile_y;
        } else {
            tile_x = dungeon_ground_item_positions[slot].x;
            tile_y = dungeon_ground_item_positions[slot].y;
            init_random_floor_item_parameters(&dungeon_ground_items[slot]);
        }
        dungeon_ground_item_positions[slot].ground_height =
            get_surface_height_at_coordinates(tile_center(tile_x), tile_center(tile_y));
        dungeon_ground_item_positions[slot].field_07 = 0;
        cycle_map_cell_flags(tile_x, tile_y, TILE_HAS_ITEM);
        dungeon_ground_item_positions[slot].sprite_source_word = get_item_sprite_source(&dungeon_ground_items[slot]);
    }

    for (; slot < 0x40; slot++) {
        dungeon_ground_items[slot].kind = ITEM_KIND_NONE;
        dungeon_ground_items[slot].subtype = 0;
    }
    generate_random_dungeon_item_drops();
}

/* Selects a floor-specific special item once when eligible, otherwise uses the weighted item table. */
s16 select_floor_item_with_special_overrides(s8 *out_group, s8 *out_index, s32 unused, s32 skip_special) {
    if ((floor_special_item_selected[0] == 0) && (skip_special == 0) && (GAME_STATE->dungeon_mode_state == 0)) {
        if (current_dungeon_floor == 12) {
            if (((PlayerRecord *)dungeon_actor_ring_anchor)->familiar_slot_state[1] == 0) {
                *out_group = 12;
                *out_index = ITEM_BLUE_COLLAR;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 15) {
            if ((test_resident_bit(0x145E) != 0) && (test_resident_bit(0x1460) == 0)
                && (has_recorded_value_pair(0xD, ITEM_GURUS_POT) == 0)) {
                *out_group = 0xD;
                *out_index = ITEM_GURUS_POT;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 28) {
            if ((test_resident_bit(0xFC3) != 0) && (test_resident_bit(0xFAD) == 0) && (has_recorded_value_pair(ITEM_KIND_HERB, ITEM_HEALING_HERB) == 0)) {
                *out_group = ITEM_KIND_HERB;
                *out_index = ITEM_HEALING_HERB;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 20) {
            if ((test_resident_bit(0xAC) != 0) && (test_resident_bit(0x12C6) == 0) && (has_recorded_value_pair(0xD, ITEM_BLUE_CAPE) == 0)) {
                *out_group = 0xD;
                *out_index = ITEM_BLUE_CAPE;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        }
        select_weighted_floor_item(out_group, out_index);
        return 0;
    } else {
        select_weighted_floor_item(out_group, out_index);
        return 0;
    }
}

/* Sets an item's parameter and flags from category-specific random rolls. */
void init_random_floor_item_parameters(DungeonItemEntry *entity_data) {
    s16 output_flags;
    s16 combined_flags;
    s16 output_value;
    s32 minus_128;
    s32 adjusted_value;
    u8 case_value;

    output_flags = 0;
    case_value = entity_data->kind;
    output_value = output_flags;
    switch (case_value) {
    case ITEM_KIND_BALL:
        output_value = 1;
        if (entity_data->subtype != ITEM_ACID_RAIN_BALL) {
            output_value = (generate_random_value() & 7) | 4;
        }
        output_flags = -0x80;
        break;
    case ITEM_KIND_SWORD:
        if (entity_data->subtype == ITEM_DARK_SWORD) {
            output_flags |= 0x40;
        }
    /* fallthrough */
    case ITEM_KIND_SHIELD:
        if (!(generate_random_value() & 3)) {
            adjusted_value = (generate_random_value() & 3) - 1;
            output_value = adjusted_value;
            if (adjusted_value < 0) {
                output_flags |= 0x40;
            }
        }
    /* fallthrough */
    case ITEM_KIND_WAND:
        minus_128 = -0x80;
        combined_flags = output_flags | minus_128;
        output_flags = combined_flags;
        if (generate_random_value() & 7) {
            break;
        }
        output_value = -1;
        output_flags = combined_flags | 0x40;
        break;
    case ITEM_KIND_EGG:
        output_value = ((generate_random_value() & 0xFFFF) % 40U) + 0x3C;
        break;
    case ITEM_KIND_HERB:
    default:
        break;
    }
    entity_data->amount = output_value;
    entity_data->flags = output_flags;
}

/* Clears the 64 words of dungeon_ground_items in reverse order. */
void clear_dungeon_cell_entries(void) {
    s32 entry_index;

    for (entry_index = 0x3F; entry_index >= 0; entry_index--) {
        ((int *)dungeon_ground_items)[entry_index] = 0;
    }
}

/* Builds cumulative category weights from eligible item definitions and their rarity flags. */
void build_cumulative_item_weights(void)
{
    s32 total_weight;
    s32 category_index;
    s32 item_index;
    s32 item_flags;
    s32 item_weight;
    s32 weight_bits;
    ItemCategory *weight_group;
    ItemRecord *records;
    s32 weight_kind;

    total_weight = 0;
    for (category_index = 1; category_index < 0x13; category_index++) {
        for (item_index = 1; item_index < item_category_groups[category_index].count; item_index++) {
            records = item_category_groups[category_index].records.full;
            item_flags = records[item_index].flags;
            if (item_flags & 0x10) {
                continue;
            }
            if ((item_flags & 0x40) && GAME_STATE->dungeon_mode_state != 2) {
                continue;
            }
            /* BYTES: the record is read a second time here; an indexed category reuses the first read. */
            weight_group = (ItemCategory *)((u8 *)item_category_groups +
                ((category_index << 3) + (category_index << 1)) * 2);
            records = weight_group->records.full;
            weight_bits = records[item_index].flags & 0x3000;
            weight_kind = (weight_bits / 0x1000) & 3;
            item_weight = 0x80;
            if (weight_kind != 0) {
                item_weight = 0x55;
                if (weight_kind != 1) {
                    item_weight = 1;
                    if (weight_kind == 2) {
                        item_weight = 0x20;
                    }
                }
            }
            total_weight += item_weight;
        }
        spawn_category_weight_totals[category_index] = total_weight;
    }
    spawn_category_weight_totals[category_index] = total_weight;
}

/* Selects an eligible category and item by rarity weight, writing zeros if the scan finds none. */
s32 select_weighted_floor_item(s8 *category_out, s8 *item_out) {
    s32 category_index;
    s32 selected_category;
    s32 rarity;
    s32 category_scale_or_weight;
    ItemCategory *category;
    s32 item_index;
    s32 scan_value;
    u16 *category_threshold;
    u16 *thresholds;
    u16 *entry;
    u16 item_flags;
    s32 cumulative_weight;
    u32 rng_result;
    u16 random_weight;
    unsigned long table_base_or_mode;
    u8 *item_category_table;
    ItemCategory *category_entry;
    u16 *threshold_base;
    u8 *item_offset;

    rng_result = generate_random_value();
    thresholds = spawn_category_weight_totals;
    random_weight = thresholds[19];
    random_weight = (rng_result & 0xFFFF) % random_weight;
    category_index = 1;
    threshold_base = thresholds;
    category_threshold = threshold_base + 1;
    category_scale_or_weight = random_weight;
    /*
     * BUG: equality selects the preceding category, but its item scan uses an exclusive upper bound. A roll at
     * a cumulative boundary falls through to item 0/0; equality should advance to the next category.
     */
    while (1) {
        if (!(*category_threshold < (u32)category_scale_or_weight)) {
            item_index = 1;
            break;
        }
        category_index += 1;
        category_threshold += 1;
        if (category_index >= 0x13) {
            item_index = 1;
            break;
        }
    }
    category_scale_or_weight = category_index * 4;
    entry = &threshold_base[category_index];
    table_base_or_mode = (unsigned long)item_category_groups;
    category = &item_category_groups[category_index];
    entry--;
    cumulative_weight = *entry;
    if (item_index < category->count) {
        scan_value = category_index << 16;
        item_category_table = (u8 *)table_base_or_mode;
        table_base_or_mode = 2;
        category_entry = category;
        selected_category = scan_value >> 16;
        item_offset = (u8 *)0x14;
loop_6:
        item_flags = *(u16 *)(item_offset + ((floor_spawns_isolated_8028BAA4_ItemCategoryRow *)(item_category_table
            + ((category_scale_or_weight + category_index) * 4)))->item_table);
        if (!(item_flags & 0x10)) {
            if ((item_flags & 0x40) && GAME_STATE->dungeon_mode_state != (s32)table_base_or_mode) {
                category_scale_or_weight = category_index * 4;
                scan_value = item_category_table[((category_scale_or_weight + category_index) * 4) + 2];
            } else {
                scan_value = *(u16 *)(item_offset + ((floor_spawns_isolated_8028BAA4_ItemCategoryRow *)category_entry)->item_table) & 0x3000;
                if (scan_value < 0) {
                    scan_value += 0xFFF;
                    rarity = (scan_value >> 0xC) & 3;
                    category_scale_or_weight = 0x80;
                    if (rarity != 0) {
                        category_scale_or_weight = 0x55;
                        if (rarity != 1) {
                            category_scale_or_weight = 1;
                            if (rarity == (s32)table_base_or_mode) {
                                category_scale_or_weight = 0x20;
                            }
                        }
                    }
                    cumulative_weight += category_scale_or_weight;
                    if (random_weight < (u32)(cumulative_weight & 0xFFFF)) {
                        *category_out = category_index;
                        *item_out = item_index;
                        return selected_category;
                    }
                } else {
                    rarity = (scan_value >> 0xC) & 3;
                    category_scale_or_weight = 0x80;
                    if (rarity != 0) {
                        category_scale_or_weight = 0x55;
                        if (rarity != 1) {
                            category_scale_or_weight = 1;
                            if (rarity == (s32)table_base_or_mode) {
                                category_scale_or_weight = 0x20;
                            }
                        }
                    }
                    cumulative_weight += category_scale_or_weight;
                    if (random_weight < (u32)(cumulative_weight & 0xFFFF)) {
                        *category_out = category_index;
                        *item_out = item_index;
                        return selected_category;
                    }
                }
                category_scale_or_weight = category_index * 4;
                scan_value = item_category_table[((category_scale_or_weight + category_index) * 4) + 2];
            }
        } else {
            category_scale_or_weight = category_index * 4;
            scan_value = item_category_table[((category_scale_or_weight + category_index) * 4) + 2];
        }
        item_index += 1;
        item_offset += sizeof(ItemRecord);
        if (item_index < scan_value) {
            goto loop_6;
        }
    }
    *category_out = 0;
    *item_out = 0;
    return 0;
}

/* Spends a floor-dependent random budget on category-14 drops at unoccupied item tiles. */
void generate_random_dungeon_item_drops(void)
{
    u8 x;
    u8 y;
    s32 budget;
    s32 cost;
    s8 amount;
    s32 flags;
    s32 type;
    s32 slot;
    s32 i;

    if (GAME_STATE->dungeon_mode_state == 2) {
        budget = current_dungeon_floor * 200;
    } else if (current_dungeon_floor < 12) {
        budget = 75;
    } else if (current_dungeon_floor < 22) {
        budget = 200;
    } else {
        budget = 700;
    }

    if (generate_random_value() & 1) {
        budget += random_dungeon_range_16(0, (budget / 2) & 0xFFFF);
    } else {
        budget -= random_dungeon_range_16(0, (budget / 2) & 0xFFFF);
    }
    while (budget >= 0) {
        slot = (s16)find_first_empty_floor_item_slot();
        if (slot < 0) {
            return;
        }

        if (budget >= 301) {
            cost = random_dungeon_range_16(160, 240);
            amount = cost / 10;
            flags = 1;
            type = ITEM_GOLD_COIN;
        } else if (budget >= 151) {
            cost = random_dungeon_range_16(80, 120);
            amount = cost;
            flags = 0;
            type = ITEM_SILVER_COIN;
        } else {
            cost = random_dungeon_range_16(16, 24);
            amount = cost;
            flags = 0;
            type = ITEM_COPPER_COIN;
        }

        while ((s16)select_dungeon_spawn_tile(&x, &y) < 0) {
        }

        for (i = 0; i < 64; i++) {
            if (dungeon_ground_items[i].kind != ITEM_KIND_NONE && dungeon_ground_item_positions[i].x == x
                && dungeon_ground_item_positions[i].y == y) {
                break;
            }
        }

        if (i == 64) {
            dungeon_ground_items[slot].subtype = type;
            dungeon_ground_items[slot].kind = ITEM_KIND_COIN;
            dungeon_ground_items[slot].flags = flags;
            dungeon_ground_items[slot].amount = amount;
            dungeon_ground_item_positions[slot].x = x;
            dungeon_ground_item_positions[slot].y = y;
            dungeon_ground_item_positions[slot].ground_height =
                get_surface_height_at_coordinates(tile_center(x), tile_center(y));
            dungeon_ground_item_positions[slot].field_07 = 0;
            cycle_map_cell_flags(x, y, TILE_HAS_ITEM);
            dungeon_ground_item_positions[slot].sprite_source_word = get_item_sprite_source(&dungeon_ground_items[slot]);
        }

        budget -= cost;
    }
}

/* Restores recorded monsters, then places and initializes saved or randomly selected floor traps. */
void restore_spawns_and_place_floor_traps(void) {
    u8 x;
    u8 y;
    s32 slot;
    s32 spawn_limit;
    s32 trap_budget;
    s32 trap_cost;
    s32 sprite_source;
    void *resource;
    ActorRecord *actor;
    u8 species;
    u8 trap_type;
    u8 amount;
    u8 object_flags;
    s32 height;
    s16 ground;
    s16 rolled_type;
    s16 rarity;

    for (slot = 0; slot < 32; slot++) {
        if (floor_objects[slot].kind == ITEM_KIND_FAMILIAR) {
            species = floor_objects[slot].subtype;
            resource = find_or_retain_sprite_resource_slot(species, 1);
            if (resource != NULL) {
                actor = load_monster_code_module(species, resource, 1)(0, dungeon_floor_object_positions[slot].x,
                                                                      dungeon_floor_object_positions[slot].y, -0x400);
                if (actor != NULL) {
                    retain_spawn_resource(species, 1);
                    func_80042640(actor, species);
                    actor->town_monster_slot = 0xFF;
                    actor->ai_mode = 0;
                    actor->experience = level_experience_table[floor_objects[slot].amount];
                    if (actor->experience >= level_experience_table[actor->level + 1]) {
                        do {
                            raise_entity_level(actor, 0);
                        } while (entity_level_thresholds[actor->level] <= (u32)actor->experience);
                    }
                    actor->town_monster_slot = generate_random_value();
                }
            }
            *(s32 *)&floor_objects[slot] = 0;
        }
    }
    if (floor_generation_state.room_count == 1) {
        spawn_limit = (generate_random_value() & 3) + 4;
    } else {
        spawn_limit = floor_generation_state.room_count / 2 + (generate_random_value() & 3);
    }
    if (spawn_limit > 32) {
        spawn_limit = 32;
    }
    trap_budget = current_dungeon_floor / 2 + (generate_random_value() & 0x3F);
    for (slot = 0; slot < 32; slot++) {
        if (floor_objects[slot].kind == ITEM_KIND_TRAP) {
            x = dungeon_floor_object_positions[slot].x;
            y = dungeon_floor_object_positions[slot].y;
            trap_type = floor_objects[slot].subtype;
            amount = floor_objects[slot].amount;
            object_flags = floor_objects[slot].flags;
            height = TERRAIN_FROM_TOP;
        } else {
            if ((floor_loaded_content_flags[0] & 8) || slot >= spawn_limit) {
                continue;
            }
            floor_objects[slot].kind = 0;
            floor_objects[slot].subtype = 0;
            trap_budget += generate_random_value() & 0xF;
            rolled_type = random_dungeon_range_16(1, 19);
            trap_type = rolled_type;
            rarity = item_category_groups[ITEM_KIND_TRAP].records.brief[trap_type].flags & 0x3000;
            if (rarity == 0x3000) {
                continue;
            }
            trap_cost = (rarity >> 10) + 4;
            if (trap_budget < trap_cost) {
                continue;
            }
            trap_budget -= trap_cost;
            if (!(dungeon_floor_flags & FLOOR_CAN_FLATTEN) &&
                (trap_type >= 15 && trap_type <= 16)) {
                continue;
            }
            floor_objects[slot].kind = ITEM_KIND_TRAP;
            floor_objects[slot].subtype = rolled_type;
            do {
            } while ((s16)select_dungeon_spawn_tile(&x, &y) < 0);
            dungeon_floor_object_positions[slot].x = x;
            dungeon_floor_object_positions[slot].y = y;
            amount = (generate_random_value() & 7) | 4;
            object_flags = 0x80;
            height = TERRAIN_FROM_TOP;
        }
        floor_objects[slot].amount = amount;
        floor_objects[slot].flags = object_flags;
        ground = sample_terrain_surface_height(tile_center(x), tile_center(y), height);
        dungeon_floor_object_positions[slot].height = dungeon_floor_object_positions[slot].ground_height = ground;
        dungeon_floor_object_positions[slot].flags = 0;
        cycle_map_cell_flags(x, y, TILE_HAS_OBJECT);
        sprite_source = floor_object_sprite_sources[trap_type];
        if (sprite_source < 0) {
            select_record_entry_and_value(&dungeon_floor_object_positions[slot], sprite_source, 0);
            dungeon_floor_object_positions[slot].flags |= 0x840;
            if (sprite_source & 0x20000000) {
                dungeon_floor_object_positions[slot].flags |= 0x100;
            }
        } else {
            if (sprite_source != 0) {
                dungeon_floor_object_positions[slot].sprite_source_word = sprite_source | 0x80000000;
            }
            dungeon_floor_object_positions[slot].flags |= 0x800;
        }
        dungeon_floor_object_positions[slot].attached_node = 0;
    }
}
/* Clears the 32 words of floor_objects in reverse order. */
void clear_dungeon_object_entries(void) {
    s32 entry_index;

    for (entry_index = 0x1F; entry_index >= 0; entry_index--) {
        ((int *)floor_objects)[entry_index] = 0;
    }
}

/* Creates a label sprite at the requested screen position with a normal or alternate tint. */
void create_floor_label_sprite(s16 x, s16 y, s16 tinted, s32 render_param)
{
    u16 flags;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    FloorLabelTransitionBody *transition;

    object = allocate_flagged_object_node(2);
    if (object != NULL) {
        object->update_callback = update_effect_position_and_scale_transition;
        register_node(object, linked_sprite_renderer_address);
        position = object->position;
        position->x.w.i = x + 0x280;
        position->y.w.i = y;
        position->z.w.i = 1;
        render_state = object->sprite;
        render_state->scale_x = ONE * 2;
        render_state->scale_y = ONE;
        render_state->source = render_param;
        if (tinted != 0) {
            render_state->color.word = 0x202080;
        } else {
            render_state->color.word = COLOR_NEUTRAL;
        }
        flags = render_state->flags;
        render_state->tpage_abr = BLEND_ADD;
        transition = NODE_BODY(object);
        render_state->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        transition->ticks_left = 0x18;
        transition->target_x = x;
    }
}

/* Creates the floor label and number sprites, or the special label used on floor 40. */
void draw_dungeon_value_and_label(void)
{
    u8 digits[3];
    u8 *digit_ptr;
    void *special_label;
    s32 draw_mode;
    s16 draw_x;
    s32 draw_y_fixed;
    s32 blank_code;
    u8 digit;
    special_label = 0;
    if (GAME_STATE->dungeon_mode_state != 2) {
        if (current_dungeon_floor == 0x28) {
            special_label = special_floor_label_sprite_source;
        }
        draw_mode = 0;
    } else {
        draw_mode = 1;
    }

    if (special_label != 0) {
        create_floor_label_sprite(0xAA, 0x78, 0, special_label);
        return;
    }

    create_floor_label_sprite(0xAA, 0x78, draw_mode, floor_label_sprite_source);
    /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
    do {
        digit_ptr = digits;
    } while (0);
    uint_to_dec_str(current_dungeon_floor, digit_ptr);

    draw_x = 0xC8;
    if (digits[1] == 0) {
        draw_x = 0xDA;
    }

    if (digits[0] != 0) {
        blank_code = 0x20;
        draw_y_fixed = 0x780000;
        do {
            digit = *digit_ptr;
            if (digit != blank_code) {
                create_floor_label_sprite(draw_x, draw_y_fixed >> 16, draw_mode, floor_digit_sprite_sources[digit]);
            }
            digit_ptr++;
            draw_x += 0x12;
        } while (*digit_ptr != 0);
    }
}
