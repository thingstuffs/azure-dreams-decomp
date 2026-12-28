#include "script_symbols.h"
#include "shared/monster_ids.h"
#include "shared/dungeon_item_entries.h"
#include "engine/graphics/sprite_list.h"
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
#include "script_symbols.h"
#include "shared/actor_property_flags.h"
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

    for (slot = 0; slot < GROUND_ITEM_COUNT; slot++) {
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

    if (floor_loaded_content_flags[0] & FLOOR_ITEMS_COMPLETE) {
        for (slot = 0; slot < GROUND_ITEM_COUNT; slot++) {
            if (dungeon_ground_items[slot].subtype != 0) {
                set_tile_flags_or_count_occupant(dungeon_ground_item_positions[slot].x,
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

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY && count_carried_items(ITEM_KIND_CRYSTAL, ITEM_WIND_CRYSTAL) < 2
        && (generate_random_value() & 3) == 0) {
        empty_slot = find_first_empty_floor_item_slot();
        if (empty_slot >= 0) {
            do {
                do {
                } while ((s16)select_dungeon_spawn_tile(&tile_x, &tile_y) < 0);
            } while (is_floor_item_tile_occupied(empty_slot, tile_x, tile_y) != 0);

            *(s32 *)&dungeon_ground_items[empty_slot] = ITEM_KIND_CRYSTAL << 8 | ITEM_WIND_CRYSTAL;
            dungeon_ground_item_positions[empty_slot].x = tile_x;
            dungeon_ground_item_positions[empty_slot].y = tile_y;
            set_tile_flags_or_count_occupant(dungeon_ground_item_positions[empty_slot].x,
                dungeon_ground_item_positions[empty_slot].y, TILE_HAS_ITEM);
        }
    }

    for (slot = 0; slot < GROUND_ITEM_COUNT; slot++) {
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
                    if ((item_category_groups[ITEM_KIND_EGG].records.full[item_subtype].flags & ITEM_NEVER_RANDOM) != 0 &&
                        (item_category_groups[ITEM_KIND_FAMILIAR].records.full[item_subtype].flags & 0x80) != 0 &&
                        item_subtype >= MONSTER_KEWNE) {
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
            get_tile_base_height_at_coordinates(tile_center(tile_x), tile_center(tile_y));
        dungeon_ground_item_positions[slot].field_07 = 0;
        set_tile_flags_or_count_occupant(tile_x, tile_y, TILE_HAS_ITEM);
        dungeon_ground_item_positions[slot].sprite_source_word = get_item_sprite_source(&dungeon_ground_items[slot]);
    }

    for (; slot < GROUND_ITEM_COUNT; slot++) {
        dungeon_ground_items[slot].kind = ITEM_KIND_NONE;
        dungeon_ground_items[slot].subtype = 0;
    }
    scatter_random_coins_on_floor();
}

/* Selects a floor-specific special item once when eligible, otherwise uses the weighted item table. */
s16 select_floor_item_with_special_overrides(s8 *out_group, s8 *out_index, s32 unused, s32 skip_special) {
    if ((floor_special_item_selected[0] == 0) && (skip_special == 0) && (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY)) {
        if (current_dungeon_floor == 12) {
            if (((PlayerRecord *)dungeon_player_actor)->familiar_slot_state[1] == 0) {
                *out_group = ITEM_KIND_GOODS;
                *out_index = ITEM_BLUE_COLLAR;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 15) {
            if ((test_resident_bit(Ftt_fkoya_isaku_scene00_first) != 0) && (test_resident_bit(Ftt_fkoya_isaku_scene01_ok) == 0)
                && (player_has_item(ITEM_KIND_TOWN_ITEM, ITEM_GURUS_POT) == 0)) {
                *out_group = ITEM_KIND_TOWN_ITEM;
                *out_index = ITEM_GURUS_POT;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 28) {
            if ((test_resident_bit(Fr_cheriru_scene06) != 0) && (test_resident_bit(Fr_hospital_scene04) == 0) && (player_has_item(ITEM_KIND_HERB, ITEM_HEALING_HERB) == 0)) {
                *out_group = ITEM_KIND_HERB;
                *out_index = ITEM_HEALING_HERB;
                floor_special_item_selected[0] = 1;
                return 1;
            }
        } else if (current_dungeon_floor == 20) {
            if ((test_resident_bit(F_okami_talk_00) != 0) && (test_resident_bit(F_okami_give_cape) == 0) && (player_has_item(ITEM_KIND_TOWN_ITEM, ITEM_BLUE_CAPE) == 0)) {
                *out_group = ITEM_KIND_TOWN_ITEM;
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
    s8 unidentified; /* ITEM_UNIDENTIFIED is the top bit of the byte, so it is loaded as -0x80 */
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
        unidentified = ITEM_UNIDENTIFIED;
        output_flags = unidentified;
        break;
    case ITEM_KIND_SWORD:
        if (entity_data->subtype == ITEM_DARK_SWORD) {
            output_flags |= ITEM_CURSED;
        }
    /* fallthrough */
    case ITEM_KIND_SHIELD:
        if (!(generate_random_value() & 3)) {
            adjusted_value = (generate_random_value() & 3) - 1;
            output_value = adjusted_value;
            if (adjusted_value < 0) {
                output_flags |= ITEM_CURSED;
            }
        }
    /* fallthrough */
    case ITEM_KIND_WAND:
        unidentified = ITEM_UNIDENTIFIED;
        combined_flags = output_flags | unidentified;
        output_flags = combined_flags;
        if (generate_random_value() & 7) {
            break;
        }
        output_value = -1;
        output_flags = combined_flags | ITEM_CURSED;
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
void clear_dungeon_ground_items(void) {
    s32 entry_index;

    for (entry_index = GROUND_ITEM_COUNT - 1; entry_index >= 0; entry_index--) {
        CLEAR_ITEM_ENTRY(&dungeon_ground_items[entry_index]);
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
    s32 rarity_bits;
    s32 rarity;

    total_weight = 0;
    for (category_index = 1; category_index < 0x13; category_index++) {
        for (item_index = 1; item_index < item_category_groups[category_index].count; item_index++) {
            item_flags = item_category_groups[category_index].records.full[item_index].flags;
            if ((item_flags & ITEM_NEVER_RANDOM) ||
                ((item_flags & ITEM_ONLY_IN_SECOND_TOWER) && GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER)) {
                item_weight = 0;
            } else {
                rarity_bits = item_category_groups[category_index].records.full[item_index].flags & ITEM_RARITY_MASK;
                rarity = (rarity_bits / 0x1000) & 3;
                if (rarity == 0) {
                    item_weight = 0x80;
                } else if (rarity == 1) {
                    item_weight = 0x55;
                } else if (rarity == 2) {
                    item_weight = 0x20;
                } else {
                    item_weight = 1;
                }
                total_weight += item_weight;
            }
        }
        spawn_cumulative_weights[category_index] = total_weight;
    }
    spawn_cumulative_weights[category_index] = total_weight;
}

/* Selects an eligible category and item by rarity weight, writing zeros if the scan finds none. */
s32 select_weighted_floor_item(s8 *category_out, s8 *item_out) {
    s32 category_index;
    s32 item_index;
    s32 item_flags;
    s32 item_weight;
    s32 rarity_bits;
    s32 rarity;
    u16 cumulative_weight;
    u16 random_weight;

    random_weight = (u16)generate_random_value() % spawn_cumulative_weights[19];
    /*
     * BUG: equality selects the preceding category, but its item scan uses an exclusive upper bound. A roll at
     * a cumulative boundary falls through to item 0/0; equality should advance to the next category.
     */
    for (category_index = 1; category_index < 0x13; category_index++) {
        if (spawn_cumulative_weights[category_index] >= random_weight) {
            break;
        }
    }
    cumulative_weight = spawn_cumulative_weights[category_index - 1];
    for (item_index = 1; item_index < item_category_groups[category_index].count; item_index++) {
        item_flags = item_category_groups[category_index].records.full[item_index].flags;
        if ((item_flags & ITEM_NEVER_RANDOM) ||
            ((item_flags & ITEM_ONLY_IN_SECOND_TOWER) && GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER)) {
            item_weight = 0;
        } else {
            rarity_bits = item_category_groups[category_index].records.full[item_index].flags & ITEM_RARITY_MASK;
            rarity = (rarity_bits / 0x1000) & 3;
            if (rarity == 0) {
                item_weight = 0x80;
            } else if (rarity == 1) {
                item_weight = 0x55;
            } else if (rarity == 2) {
                item_weight = 0x20;
            } else {
                item_weight = 1;
            }
            cumulative_weight += item_weight;
            if (cumulative_weight > random_weight) {
                *category_out = category_index;
                *item_out = item_index;
                return (s16)category_index;
            }
        }
    }
    *category_out = 0;
    *item_out = 0;
    return 0;
}

/* Spends a floor-dependent random budget on category-14 drops at unoccupied item tiles. */
void scatter_random_coins_on_floor(void)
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

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_SECOND_TOWER) {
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
        slot = find_first_empty_floor_item_slot();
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

        for (i = 0; i < GROUND_ITEM_COUNT; i++) {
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
                get_tile_base_height_at_coordinates(tile_center(x), tile_center(y));
            dungeon_ground_item_positions[slot].field_07 = 0;
            set_tile_flags_or_count_occupant(x, y, TILE_HAS_ITEM);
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
    FloorObjectSpriteSource source;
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

    for (slot = 0; slot < FLOOR_OBJECT_COUNT; slot++) {
        if (floor_objects[slot].kind == ITEM_KIND_FAMILIAR) {
            species = floor_objects[slot].subtype;
            resource = find_or_retain_sprite_resource_slot(species, MONSTER_SLOT_FLOOR);
            if (resource != NULL) {
                actor = load_monster_code_module(species, resource, 1)(MONSTER_SPAWN_WILD, dungeon_floor_object_positions[slot].x,
                                                                      dungeon_floor_object_positions[slot].y, -0x400);
                if (actor != NULL) {
                    retain_spawn_resource(species, MONSTER_SLOT_FLOOR);
                    func_80042640(actor, species);
                    actor->creature.town_monster_slot = TOWN_MONSTER_NONE;
                    actor->creature.ai_mode = FAMILIAR_USES_ALL;
                    actor->creature.experience = level_experience_table[floor_objects[slot].amount];
                    if (actor->creature.experience >= level_experience_table[actor->creature.level + 1]) {
                        do {
                            raise_entity_level(actor, 0);
                        } while (entity_level_thresholds[actor->creature.level] <= (u32)actor->creature.experience);
                    }
                    actor->creature.town_monster_slot = generate_random_value();
                }
            }
            CLEAR_ITEM_ENTRY(&floor_objects[slot]);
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
    for (slot = 0; slot < FLOOR_OBJECT_COUNT; slot++) {
        if (floor_objects[slot].kind == ITEM_KIND_TRAP) {
            x = dungeon_floor_object_positions[slot].x;
            y = dungeon_floor_object_positions[slot].y;
            trap_type = floor_objects[slot].subtype;
            amount = floor_objects[slot].amount;
            object_flags = floor_objects[slot].flags;
            height = TERRAIN_FROM_TOP;
        } else {
            if ((floor_loaded_content_flags[0] & FLOOR_OBJECTS_COMPLETE) || slot >= spawn_limit) {
                continue;
            }
            floor_objects[slot].kind = 0;
            floor_objects[slot].subtype = 0;
            trap_budget += generate_random_value() & 0xF;
            rolled_type = random_dungeon_range_16(1, 19);
            trap_type = rolled_type;
            rarity = item_category_groups[ITEM_KIND_TRAP].records.brief[trap_type].flags & ITEM_RARITY_MASK;
            if (rarity == ITEM_RARITY_MASK) {
                continue;
            }
            trap_cost = (rarity >> 10) + 4;
            if (trap_budget < trap_cost) {
                continue;
            }
            trap_budget -= trap_cost;
            if (!(dungeon_floor_flags & FLOOR_CAN_FLATTEN) &&
                (trap_type >= TRAP_ID_CRACK && trap_type <= TRAP_ID_UPHEAVAL)) {
                continue;
            }
            floor_objects[slot].kind = ITEM_KIND_TRAP;
            floor_objects[slot].subtype = rolled_type;
            do {
            } while ((s16)select_dungeon_spawn_tile(&x, &y) < 0);
            dungeon_floor_object_positions[slot].x = x;
            dungeon_floor_object_positions[slot].y = y;
            amount = (generate_random_value() & 7) | 4;
            object_flags = TRAP_HIDDEN;
            height = TERRAIN_FROM_TOP;
        }
        floor_objects[slot].amount = amount;
        floor_objects[slot].flags = object_flags;
        ground = sample_terrain_surface_height(tile_center(x), tile_center(y), height);
        dungeon_floor_object_positions[slot].height = dungeon_floor_object_positions[slot].ground_height = ground;
        dungeon_floor_object_positions[slot].flags = 0;
        set_tile_flags_or_count_occupant(x, y, TILE_HAS_OBJECT);
        source = floor_object_sprite_sources[trap_type];
        if (FLOOR_SPRITE_IS_LIST(source.word)) {
            select_record_entry_and_value(&dungeon_floor_object_positions[slot], source.list, 0);
            dungeon_floor_object_positions[slot].flags |= SPRITE_ANIM_PAUSED | FLOOR_OBJECT_ANIMATED;
            if (source.word & FLOOR_SPRITE_FLAT) {
                dungeon_floor_object_positions[slot].flags |= FLOOR_OBJECT_LIES_FLAT;
            }
        } else {
            if (source.word != 0) {
                FloorObjectSpriteSource picture;

                picture.word = source.word | 0x80000000;
                dungeon_floor_object_positions[slot].sprite_source = picture.part;
            }
            dungeon_floor_object_positions[slot].flags |= SPRITE_ANIM_PAUSED;
        }
        dungeon_floor_object_positions[slot].attached_node = 0;
    }
}
/* Clears the 32 words of floor_objects in reverse order. */
void clear_dungeon_object_entries(void) {
    s32 entry_index;

    for (entry_index = FLOOR_OBJECT_COUNT - 1; entry_index >= 0; entry_index--) {
        CLEAR_ITEM_ENTRY(&floor_objects[entry_index]);
    }
}

/* Creates a label sprite at the requested screen position with a normal or alternate tint. */
void create_floor_label_sprite(s16 x, s16 y, s16 tinted, SpritePartCommand *sprite_source)
{
    u16 flags;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    FloorLabelTransitionBody *transition;

    object = allocate_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        object->update_callback = update_effect_position_and_scale_transition;
        register_node(object, draw_linked_sprites);
        position = object->position;
        position->x.w.i = x + 0x280;
        position->y.w.i = y;
        position->z.w.i = 1;
        render_state = object->sprite;
        render_state->scale_x = ONE * 2;
        render_state->scale_y = ONE;
        render_state->source = sprite_source;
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
void create_floor_label_and_number_sprites(void)
{
    u8 digits[3];
    u8 *digit_ptr;
    SpritePartCommand *special_label;
    s32 draw_mode;
    s16 draw_x;
    s32 draw_y_fixed;
    s32 blank_code;
    u8 digit;
    special_label = 0;
    if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) {
        if (current_dungeon_floor == DUNGEON_TOP_FLOOR) {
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
