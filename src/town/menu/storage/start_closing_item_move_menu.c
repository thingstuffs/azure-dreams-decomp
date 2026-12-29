#include "common.h"
#include "town/shop/object.h"
#include "town/shop.h"


/* Gives the object, if there is one, close_item_move_menu as its update. */
void start_closing_item_move_menu(ObjectNodeHeader *object) {
    if (object != NULL) {
        object->update_callback = &close_item_move_menu;
    }
}
