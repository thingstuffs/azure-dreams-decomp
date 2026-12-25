#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"



/* The name of the ordered dish. */
s32 get_selected_row_field_8(void) {
    return restaurant_dishes[selected_dish_index].name;
}
