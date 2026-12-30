#include "common.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* Gives the object, if there is one, release_item_menu_display as its update. */
void schedule_item_menu_child_release(ObjectNodeHeader *object) {
    if (object != NULL) {
        object->update_callback = &release_item_menu_display;
    }
}
