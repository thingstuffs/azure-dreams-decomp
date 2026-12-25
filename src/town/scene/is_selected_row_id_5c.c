#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"



/* Whether the ordered dish is the fried prawns. */
s32 is_selected_row_id_5c(void) {
    return restaurant_dishes[selected_dish_index].dish_number == 0x5C;
}
