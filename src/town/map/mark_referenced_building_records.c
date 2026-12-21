#include "common.h"
#include "town/map/building_grid_g00638.h"
#include "town/map.h"
#include "town/map/variant_data.h"

/* Clears record flags, then marks records referenced by nonzero indices in the strided list. */
void mark_referenced_building_records(void) {
    s32 entryIndex;
    u8 *indexPageCursor;
    TownBuildingRecord *recordBase;
    u8 recordIndex;
    s16 markedFlag;

    entryIndex = 0x42;
    do {
        town_building_records[entryIndex].marked = 0;
        entryIndex--;
    } while (entryIndex >= 0);

    entryIndex = 0;
    recordBase = town_building_records;
    markedFlag = 1;
    /* BYTES: Removing the one-trip loop changes the building scan (B20-307a). */
    do {
        indexPageCursor = (u8 *)0x80010000;
    } while (0);
    do {
        recordIndex = ((TownBuildingSlotCursor *)indexPageCursor)->building_id;
        if (recordIndex != 0) {
            recordBase[recordIndex].marked = markedFlag;
        }
        entryIndex++;
        indexPageCursor += 2;
    } while (entryIndex < 0x22);
}
