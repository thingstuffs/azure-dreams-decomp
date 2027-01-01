/* Set lshop special flag. */
#include "shared/dungeon_item_entries.h"
#include "town/scene/common/shop_transactions.h"
#include "shared/item_ids.h"
#include "town/player/script_flags.h"
#include "town/shop/state.h"
#include "town/shop/object.h"

/* Set flag F_sell_mizu_medaru when the item is the Water Medal. */
void set_water_medal_sold_flag(DungeonItemEntry *item) {
    if ((item->kind == ITEM_KIND_TOWN_ITEM) && (item->subtype == ITEM_WATER_MEDAL)) {
        set_script_flag_bit(F_sell_mizu_medaru);
    }
}

/* Skip furniture and unselected entries. For purchases, add the items to inventory. Otherwise flag any Water Medal sale
 * and remove the items. Compact the inventory list afterward. */
void apply_shop_transaction(DungeonItemEntry *entries, s32 entry_mode) {
    s32 mode_or_kind;
    DungeonItemEntry *entry;
    s32 entry_index;
    s32 mode;

    mode_or_kind = entry_mode;
    entry = entries;
    mode = mode_or_kind;
    entry_index = 0;
    if (entry->kind != ITEM_KIND_NONE) {
        mode_or_kind = ITEM_KIND_FURNITURE;
        do {
            if ((entry->flags & SHOP_ENTRY_SELECTED) && entry->kind != mode_or_kind) {
                if (mode == SHOP_TRANSACTION_BUY) {
                    append_town_item(entry);
                    entry++;
                } else {
                    set_water_medal_sold_flag(entry);
                    release_lshop_entry(entry_index);
                    entry++;
                }
            } else {
                entry++;
            }
            entry_index++;
        } while (entry->kind != ITEM_KIND_NONE);
    }
    compact_lshop_entry_list();
}
