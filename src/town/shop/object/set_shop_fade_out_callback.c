#include "common.h"
#include "town/shop/object.h"
#include "town/shop/state.h"

/* Gives the object, if there is one, fade_out_shop_window as its update. */
void set_shop_fade_out_callback(ObjectNodeHeader *object) {
    if (object != NULL) {
        object->update_callback = &fade_out_shop_window;
    }
}
