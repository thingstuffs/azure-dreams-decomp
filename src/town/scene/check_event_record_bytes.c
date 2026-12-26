#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/town_event_buffer.h"
#include "town/scene.h"
#include "shared/item_ids.h"


/* Check for record bytes 13 and 4 with flag 0x20 set. */
s32 check_event_record_bytes(void) {
    if (town_event_records[1].kind != ITEM_KIND_TOWN_ITEM) {
        return 0;
    }
    if (town_event_records[1].subtype == ITEM_MUSIC_BOX) {
        if (town_event_records[1].flags & SHOP_ENTRY_SELECTED) {
            return 1;
        }
    }
    return 0;
}
