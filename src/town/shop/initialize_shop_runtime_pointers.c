#include "town/scene/event.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/data.h"

/* Calls select_town_response_data and sets the first pointer slot to shop_selected_object_set_data. */
void bind_selected_runtime_pointer(void) {
    select_town_response_data();
    shop_selected_active_sets[0] = &shop_selected_object_set_data;
}
