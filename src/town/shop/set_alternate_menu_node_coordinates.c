#include "common.h"
#include "town/menu.h"
#include "town/shop.h"


void position_storage_menu_cursors(ObjectNodeHeader *node) {
    StorageMenuObject *menu = NODE_BODY(node);

    position_storage_menu_cursor_pair(menu);
}
