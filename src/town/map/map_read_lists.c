#include "common.h"
#include "shared/game_state.h"
#include "shared/runtime_dispatch.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/building_cursor_input.h"
#include "town/map/event_entry_data.h"
#include "town/map/variant_data.h"

/* Builds the null-terminated lists of CD reads for the town map.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc. */

/* Build a null-terminated list with one or three entries for the current event. */
void build_current_event_entry_list(void) {
    CdReadCommand **entries;
    s32 entry_count;

    entries = town_current_event_entry_list;
    entries[0] = &town_map_primary_entry;
    entry_count = 1;
    if (town_map_event_kind != SCENE_PLACE_RUN) {
        entry_count = 3;
        entries[1] = &town_map_secondary_entry;
        entries[2] = &town_map_tertiary_entry;
    }
    entries[entry_count] = NULL;
}

#define MAP_FULL_PREFIX_COUNT 3

/* Builds a null-terminated entry list for the current map kind and variant. */
void build_map_variant_entry_list(void) {
    s32 count;
    s32 i;

    count = 1;
    town_map_entry_list[0] = &town_map_primary_entry;
    if (town_map_event_kind < SCENE_TOWN_RUN || town_map_event_kind > SCENE_PLACE_RUN) {
        count = MAP_FULL_PREFIX_COUNT;
        town_map_entry_list[1] = &town_map_secondary_entry;
        town_map_entry_list[2] = &town_map_tertiary_entry;
    }
    switch (town_map_variants[town_map_selection_state[MAP_SELECTION_BUILDING]].tile_entry) {
    case 5:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = &town_map_kind_5_default_resource; break;
        case 0xB: town_map_entry_list[count++] = &town_map_kind_5_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = &town_map_kind_5_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = &town_map_kind_5_variant_13_resource; break;
        }
        town_map_entry_list[count++] = &town_map_shared_second_resource;
        break;
    case 0xF:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = &town_map_kind_15_default_resource; break;
        case 0xB: town_map_entry_list[count++] = &town_map_kind_15_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = &town_map_kind_15_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = &town_map_kind_15_variant_13_resource; break;
        }
        town_map_entry_list[count++] = &town_map_shared_second_resource;
        break;
    case 0x10:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = &town_map_kind_16_default_resource; break;
        case 0xB: town_map_entry_list[count++] = &town_map_kind_16_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = &town_map_kind_16_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = &town_map_kind_16_variant_13_resource; break;
        }
        town_map_entry_list[count++] = &town_map_shared_second_resource;
        break;
    default:
        for (i = 0; i < 2; i++) {
            town_map_entry_list[count++] =
                town_map_entry_pairs_by_kind[town_map_variants[town_map_selection_state[MAP_SELECTION_BUILDING]]
                                                 .tile_entry][i];
        }
        break;
    }
    town_map_entry_list[count] = NULL;
}
