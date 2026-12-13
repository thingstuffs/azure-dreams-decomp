#include "common.h"
#include "m2c_compat.h"

#include "town/shop.h"
#include "town/shop/item.h"

/* Dispatch the menu state callback with the object payload and supplied argument; returns the callback's result. */
s32 invoke_item_menu_object_callback(ObjectNodeHeader *object, struct DungeonItemEntry *callback_arg) {
    return dispatch_item_menu_entry_callback(NODE_BODY(object), callback_arg);
}
