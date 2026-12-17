#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/restaurant_mode_responses.h"


/* Return the cached blob when the cue is already playing, otherwise start it and return the state's row. */
s32 get_cue_table_entry(void) {
    s32 *indexp;
    s32 result;

    indexp = &selected_scene_row_index;
    if (get_script_flag_mask(*indexp + 0x147A) != 0) {
        result = (s32)restaurant_active_cue_response;
    } else {
        set_script_flag_bit(*indexp + 0x147A);
        result = scene_rows[*indexp].cue;
    }
    return result;
}

/* The index address is kept across the flag calls for the reload that selects the row. */
