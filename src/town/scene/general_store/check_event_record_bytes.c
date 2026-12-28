#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/town_event_buffer.h"
#include "town/scene.h"
#include "shared/item_ids.h"


/* Return 1 when town event record 1 holds the music box with SHOP_ENTRY_SELECTED set, else 0. */
s32 check_music_box_selected(void) {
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
