/* Process flagged entries and clear scene history. */
#include "shared/dungeon_item_entries.h"
#include "town/scene/flagged_entry_actions_g00711.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/history.h"
#include "shared/item_ids.h"
#include "town/shop.h"

/* Empty the goods history: clear the history itself and its head indices. */
void clear_state_history_and_head_indices(void) {
    GameState *context_base;

    context_base = town_scene_root->town_state;
    clear_bytes(context_base->goods_history[0], 0xC0);
    clear_bytes(context_base->goods_history_heads, 0x10);
}

/* Apply the furniture marked for purchase: set each one's save flag and any bike flag, or empty the goods history for
 * Remove All Furniture. */
void process_flagged_goods_entries(void) {
    DungeonItemEntry *entry;
    u8 entry_code;

    entry = town_event_records;
    entry_code = entry->kind;
    if (entry_code == 0) {
        return;
    }

    do {
        if ((entry_code == ITEM_KIND_FURNITURE) && (entry->flags & SHOP_ENTRY_SELECTED)) {
            entry_code = entry->subtype;
            if (entry_code == ITEM_REMOVE_ALL_FURNITURE) {
                clear_state_history_and_head_indices();
            } else {
                if (entry_code == ITEM_AURA_BIKE) {
                    set_script_flag_bit(F_get_bike);
                } else if (entry_code == ITEM_AURA_BIKE_BOOSTER) {
                    set_script_flag_bit(F_get_bike_b);
                }
                set_script_flag_bit(entry->subtype + GOODS_SAVE_FLG_00);
                set_script_flag_bit(F_sb22_goods_first);
                func_8001844C(entry->subtype);
            }
        }
        entry++;
        entry_code = entry->kind;
    } while (entry_code != 0);
}
