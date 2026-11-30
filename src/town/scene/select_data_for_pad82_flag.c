#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


/* Select one of two data pointers based on the query for 0xD83. */
void *select_data_for_pad82_flag(s32 unused_value, s32 unused_special_value, s32 unused_code) {
    void *dispatch_result;

    if (get_script_flag_mask(Ftt_pad82) != 0) {
        dispatch_result = D_8001EC6A;
    } else {
        dispatch_result = D_8001EB20;
    }
    return dispatch_result;
}
