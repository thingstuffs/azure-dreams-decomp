#include "common.h"

#include "town/shop.h"
#include "town/shop/item.h"

/* Use the menu object's selected row to choose a callback, pass it the item and return its result. */
s32 invoke_item_menu_object_callback(ObjectNodeHeader *object, struct DungeonItemEntry *callback_arg) {
    return dispatch_item_menu_entry_callback(NODE_BODY(object), callback_arg);
}
