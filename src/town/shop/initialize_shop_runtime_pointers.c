#include "town/scene/event.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/data.h"

/* Calls select_town_response_data and sets the first pointer slot to D_80018810. */
void bind_selected_runtime_pointer(void) {
    select_town_response_data();
    shop_selected_active_sets[0] = &D_80018810;
}
