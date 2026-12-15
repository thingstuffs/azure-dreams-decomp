#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop.h"

/* Find the first vacant snapshot (species zero) among count records. */
s32 find_first_vacant_record(const TownSlotSnapshot *records, s32 count) {
    s32 index;
    for (index = 0; index < count; index++, records++) {
        if (records->species == 0) {
            return index;
        }
    }
    return -1;
}
