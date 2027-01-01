/* Process flagged entries and clear scene history. */
#include "shared/dungeon_item_entries.h"
#include "town/scene/general_store/furniture_purchases_and_removal.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/history.h"
#include "shared/item_ids.h"
#include "town/shop.h"

/* Empty the goods history: clear the history itself and its head indices. */
void clear_state_history_and_head_indices(void) {
    GameState *game;

    game = town_scene_root->town_state;
    clear_bytes(game->goods_history[0], 0xC0);
    clear_bytes(game->goods_history_heads, 0x10);
}

/* Apply the furniture marked for purchase: set each one's save flag and any bike flag, or empty the goods history for
 * Remove All Furniture. */
void process_flagged_goods_entries(void) {
    DungeonItemEntry *entry;
    u8 item_kind;
    u8 furniture_id;

    entry = town_event_records;
    item_kind = entry->kind;
    if (item_kind == ITEM_KIND_NONE) {
        return;
    }

    do {
        if ((item_kind == ITEM_KIND_FURNITURE) && (entry->flags & SHOP_ENTRY_SELECTED)) {
            furniture_id = entry->subtype;
            if (furniture_id == ITEM_REMOVE_ALL_FURNITURE) {
                clear_state_history_and_head_indices();
            } else {
                if (furniture_id == ITEM_AURA_BIKE) {
                    set_script_flag_bit(F_get_bike);
                } else if (furniture_id == ITEM_AURA_BIKE_BOOSTER) {
                    set_script_flag_bit(F_get_bike_b);
                }
                set_script_flag_bit(entry->subtype + GOODS_SAVE_FLG_00);
                set_script_flag_bit(F_sb22_goods_first);
                prepend_entry_to_group_history(entry->subtype);
            }
        }
        entry++;
        item_kind = entry->kind;
    } while (item_kind != ITEM_KIND_NONE);
}
