#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"

/* Whether the ordered dish earns one of the two last remarks. */
s32 is_selected_row_byte_at_least_2(void) {
    return restaurant_dishes[selected_dish_index].remark_index >= 2;
}
