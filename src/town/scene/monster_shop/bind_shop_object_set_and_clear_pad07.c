#include "town/scene/event.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/data.h"

/* Clears the script flag F_sbs20_pad07 and makes shop_selected_object_set_data the first active object set. */
void bind_shop_object_set_and_clear_pad07(void) {
    clear_script_flag_sbs20_pad07();
    shop_selected_active_sets = shop_selected_object_set_data;
}
