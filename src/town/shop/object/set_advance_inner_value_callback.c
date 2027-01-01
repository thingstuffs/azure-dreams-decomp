#include "town/shop/display_objects.h"
#include "town/shop.h"
#include "town/shop/object.h"

/* Sets the object's pointer to update_money_panel_exit. */
void start_money_panel_exit(ObjectNodeHeader *object) {
    object->update_callback = &update_money_panel_exit;
}
