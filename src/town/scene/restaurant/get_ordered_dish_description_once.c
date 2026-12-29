#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/restaurant_mode_responses.h"


/* The description of the ordered dish, told once; after that the common answer. */
s32 get_ordered_dish_description_once(void) {
    s32 *indexp;
    s32 result;

    indexp = &selected_dish_index;
    if (get_script_flag_mask(*indexp + 0x147A) != 0) {
        result = (s32)restaurant_active_cue_response;
    } else {
        set_script_flag_bit(*indexp + 0x147A);
        result = restaurant_dishes[*indexp].description;
    }
    return result;
}

/* The index address is kept across the flag calls for the reload that selects the row. */
