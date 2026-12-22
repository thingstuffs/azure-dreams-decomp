#include "common.h"
#include "shared/game_state.h"
#include "town/map.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#include "town/map/map_cursor_input_g00641.h"
#include "town/map/event_entry_data.h"

/* Builds a null-terminated entry list for the current map kind and variant. */
void build_map_variant_entry_list(void) {
    s32 count;
    s32 i;
    /* BYTES: reload the variant table address on the default switch path. */
    unsigned long records;
    u8 *state;
    TownBuildingRecord *map_records;

    count = 1;
    town_map_entry_list[0] = town_map_primary_entry;
    if ((u32)(town_map_event_kind - 0x16) >= 2U) {
        count = 3;
        town_map_entry_list[1] = town_map_secondary_entry;
        town_map_entry_list[2] = town_map_tertiary_entry;
    }
    map_records = town_map_variants;
    switch (map_records[town_map_selection_state[6]].tile_entry) {
    case 5:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = town_map_kind_5_default_resource; break;
        case 0xB: town_map_entry_list[count++] = town_map_kind_5_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = town_map_kind_5_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = town_map_kind_5_variant_13_resource; break;
        }
        town_map_entry_list[count++] = town_map_optional_entry;
        break;
    case 0xF:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = town_map_kind_15_default_resource; break;
        case 0xB: town_map_entry_list[count++] = town_map_kind_15_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = town_map_kind_15_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = town_map_kind_15_variant_13_resource; break;
        }
        town_map_entry_list[count++] = town_map_optional_entry;
        break;
    case 0x10:
        switch (GAME_STATE->goods_history[TOWN_MAP_GOODS_GROUP][0]) {
        default: town_map_entry_list[count++] = town_map_kind_16_default_resource; break;
        case 0xB: town_map_entry_list[count++] = town_map_kind_16_variant_11_resource; break;
        case 0xC: town_map_entry_list[count++] = town_map_kind_16_variant_12_resource; break;
        case 0xD: town_map_entry_list[count++] = town_map_kind_16_variant_13_resource; break;
        }
        town_map_entry_list[count++] = town_map_optional_entry;
        break;
    default:
        i = 0;
        records = (unsigned long)town_map_variants;
        state = town_map_selection_state;
        do {
            TownBuildingRecord *record = (TownBuildingRecord *)(state[6] * sizeof(*record) + records);

            town_map_entry_list[count++] = town_map_entry_pairs_by_kind[record->tile_entry][i];
            i++;
        } while (i < 2);
        break;
    }
    town_map_entry_list[count] = 0;
}
