#include "town/scene/record_queries.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


/* Select one of two data pointers based on the query for 0xD83. */
void *select_data_for_pad82_flag(struct SceneObjectSet *unused_set, s32 entry_index, s32 code) {
    void *dispatch_result;

    if (get_script_flag_mask(Ftt_pad82) != 0) {
        dispatch_result = town_pad82_action_set_response;
    } else {
        dispatch_result = town_pad82_action_clear_response;
    }
    return dispatch_result;
}
