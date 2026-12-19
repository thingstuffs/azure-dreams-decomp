#include "town/scene/record_actions.h"
#include "town/scene/hospital_grid_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"


/* Update flag 0x681 when triggered and dispatch the corresponding record. */
void *lookup_entry_after_grid_match(TownObjectSet *dispatch_context, s32 unused, s32 dispatch_arg)
{
    TownServiceTable *callback_table;
    void *response;

    if (check_callback_record_bytes(1, 8) != 0) {
        callback_table = town_scene_root->services;
        callback_table->callback_078(0);
        set_script_flag_bit(F_sbs16_pad07);
        response = apply_entry_position(&hospital_grid_matched_response_entries, &scene_request_context, dispatch_context, dispatch_arg);
    } else if (get_script_flag_mask(F_sbs16_pad07) == 0) {
        response = apply_entry_position(&hospital_grid_unmatched_response_entries, &scene_request_context, dispatch_context, dispatch_arg);
    } else {
        response = apply_entry_position(&hospital_grid_matched_response_entries, &scene_request_context, dispatch_context, dispatch_arg);
    }
    return response;
}
