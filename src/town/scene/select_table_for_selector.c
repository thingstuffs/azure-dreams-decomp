#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/restaurant_mode_responses.h"

extern u8 scene_selector_one_mode_three_data[];
extern u8 scene_selector_one_default_data[];

/* Return the table for the selector: 8 plays a cue and resolves by state, 1 picks one of two blobs. */
s32 select_table_for_selector(s32 unused_a, s32 unused_b, s32 selector) {
    s32 result = 0;

    if (selector == 8) {
        set_script_flag_bit(Ft_paty_love);
        result = select_fallback_when_below_threshold(restaurant_patty_love_selector_response_pointers[scene_dispatch_mode_index]);
    } else if (selector == 1) {
        if (scene_dispatch_mode_index != 3) {
            result = (s32)scene_selector_one_default_data;
        } else {
            result = (s32)scene_selector_one_mode_three_data;
        }
    }

    return result;
}

/* MECHANISM: The 0x18 ra-only frame and the single-exit `result` shape are retail's:
   the row's two `j 0x80017284` words are jumps to its own epilogue (true base
   0x80017208, target row+0x7C = `lw ra`), each with the arm's value for the common
   `move v0,v1` in the delay slot. */
