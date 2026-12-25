#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"


/* What is said before the total of the bill. */
s32 get_selected_row_field_12(void) {
    return restaurant_dishes[selected_dish_index].bill_lead_in;
}
