#include "common.h"
#include "shared/town_building_ids.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/devkit.h"

/* Return the index of the first matching byte or, if none matches, the index of the terminating zero. */
s32 find_devkit_callback_value_index(void) {
    TownLookupList byte_table;
    s32 callback_value;
    s32 index;

    byte_table = devkit_callback_lookup_bytes;
    callback_value = devkit_callback_owner[0]->f_LandBuildingNo(TOWN_LOT_PLAYER_HOME);
    index = 0;
    while (byte_table.ids[index] != 0) {
        if (byte_table.ids[index] == callback_value) {
            break;
        }
        index++;
    }
    return index;
}
