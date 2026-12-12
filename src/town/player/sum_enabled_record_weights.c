#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"

typedef struct {
    u8 bytes[8];
} ByteBlock8;

extern ByteBlock8 enabled_record_type_weights;

/* Sum the weights selected by type flags for enabled records. */
s32 sum_enabled_record_weights(void) {
    ByteBlock8 weights;
    s32 record_index;
    s32 total_weight;
    u8 flags;
    GameState *game;
    TownSceneBanks *banks;
    TownBuildingRecord *type_table;

    total_weight = 0;
    banks = town_scene_root->unk_30;
    type_table = banks->buildings;
    weights = enabled_record_type_weights;
    record_index = total_weight;
    do {
        game = (GameState *)town_scene_root->town_state;
        flags = type_table[game->building_slots[record_index][0]].type_flags;
        if (flags & 1) {
            total_weight += weights.bytes[(flags >> 3) & 7];
        }
        record_index++;
    } while (record_index < 0x22);
    return total_weight;
}
