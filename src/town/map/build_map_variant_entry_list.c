#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#include "town/map/building_cursor_input.h"
#include "town/map/event_entry_data.h"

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
