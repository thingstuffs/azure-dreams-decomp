#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"



/* The text that repeats the order. */
s32 get_selected_row_field_4(void) {
    return restaurant_dishes[selected_dish_index].order_text;
}
