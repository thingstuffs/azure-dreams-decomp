/* Set lshop special flag.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8032E634, CL:town/func_8032E6A8, CL:town/func_8032E9EC.
 */
#include "town/shop/state/set_lshop_special_flag_g00699.h"
#include "shared/item_ids.h"
#include "town/player/script_flags.h"
#include "town/shop/state.h"
#include "town/shop/object.h"

/* Set flag 0x11F8 when the record bytes are 2 and 0xD. */
void set_water_medal_sold_flag(DungeonItemEntry *record) {
    if ((record->kind == 0xD) && (record->subtype == ITEM_WATER_MEDAL)) {
        set_script_flag_bit(F_sell_mizu_medaru);
    }
}

/* Processes flagged four-byte entries according to the mode, skipping type 0x18. */
void apply_shop_transaction(void *entries, s32 entry_mode)
{
    s32 mode_or_kind;
    DungeonItemEntry *entry;
    s32 entry_index;
    s32 mode;

    mode_or_kind = entry_mode;
    entry = entries;
    mode = mode_or_kind;
    entry_index = 0;
    if (entry->kind != 0) {
        mode_or_kind = 0x18;
        do {
            if ((entry->flags & 0x20) && entry->kind != mode_or_kind) {
                if (mode == 0) {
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
        } while (entry->kind != 0);
    }
    compact_lshop_entry_list();
}
