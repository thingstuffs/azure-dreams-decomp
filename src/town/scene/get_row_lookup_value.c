#include "town/data.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"


/* The remark on the ordered dish. */
s32 get_row_lookup_value(void) {
    return restaurant_dish_remarks[restaurant_dishes[selected_dish_index].remark_index];
}
