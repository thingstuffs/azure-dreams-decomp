#include "town/scene/event.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/data.h"

/* Clears the script flag sbs20_pad07 and sets the first pointer slot to shop_selected_object_set_data. */
void bind_shop_object_set_and_clear_pad07(void) {
    clear_script_flag_sbs20_pad07();
    shop_selected_active_sets[0] = &shop_selected_object_set_data;
}
