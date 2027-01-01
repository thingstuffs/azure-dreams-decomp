/* Shop state initialization. */
#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script/vm.h"
#include "shared/object_node.h"
#include "town/shop/shop_menu_lifecycle_and_script_state.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* Save the address in variable 14 and the window's return stack. */
void save_shop_script_state(ShopMenu *shop) {
    shop->resume_script = script_address_from_word(runtime_script_state.script_data.variables[14]);
    shop->returns = runtime_script_state.window.returns;
}

/* Resume the saved script with its return stack. */
void restore_shop_script_state(ShopMenu *shop) {
    runtime_script_state.script_start = shop->resume_script;
    runtime_script_state.window.cursor = shop->resume_script;
    runtime_script_state.window.text_advance_mode = MESSAGE_TEXT_PACED;
    runtime_script_state.window.message_handler = NULL;
    runtime_script_state.window.returns = shop->returns;
}

/* open_shop: Allocate and initialize the shop and its resources, cleaning up if either resource fails. */
ObjectNodeHeader *open_shop(s32 unused, s32 price_mode, s32 multi_select_mode, DungeonItemEntry *items) {
    ObjectNodeHeader *money_widget;
    ShopMenu *shop_state;
    ObjectNodeHeader *shop;

    shop = alloc_flagged_object_node(0);
    if (shop != NULL) {
        shop_state = NODE_BODY(shop);
        shop_state->grid.entry_base = items;
        shop_state->grid.price_mode = price_mode;
        shop_state->grid.multi_select_mode = multi_select_mode;
        shop_state->grid.repeat_ticks = 6;
        refresh_paged_selection_state(&shop_state->grid);
        shop->update_callback = &update_shop_input_delay;
        shop_state->grid.window_node = create_paged_shop_item_list(
            shop, shop_state->grid.selected_index, shop_state->grid.entry_count, shop_state->grid.page,
            shop_state->grid.last_page, shop_state->grid.entry_base, price_mode);
        money_widget = create_floating_number_widget(shop, 72, -12);
        shop_state->grid.money_widget = money_widget;
        if ((shop_state->grid.window_node == NULL) || (money_widget == NULL)) {
            close_shop(shop_state);
            shop = NULL;
        }
        save_shop_script_state(shop_state);
    }
    return shop;
}

/* Marks the shop record for cleanup, updates its child handlers, and restores shared shop state. */
void close_shop(ShopMenu *shop) {
    ObjectNodeHeader *list_node;
    NODE_HEADER(shop)->flags |= NODE_REMOVE;
    list_node = shop->grid.window_node;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    set_shop_fade_out_callback(list_node);
    set_advance_inner_value_callback(shop->grid.money_widget);
    runtime_script_state.script_data.variables[SHOP_SELECTION_VARIABLE] = shop->grid.selected_index;
    restore_shop_script_state(shop);
}
