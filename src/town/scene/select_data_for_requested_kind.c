#include "common.h"
#include "town/scene/paired_scene_data.h"

#include "town/scene.h"

/* Selects data for the requested kind or falls back to the lookup arguments. */
void *select_data_for_requested_kind(s32 lookup_id, s32 lookup_index, s32 data_kind) {
    if (data_kind == 1) {
        return paired_scene_shared_choice_response;
    }
    if (data_kind == 5) {
        return paired_scene_kind_five_response;
    }
    if (data_kind == 4) {
        return paired_scene_kind_four_response;
    }
    return select_first_or_later_use_value(lookup_id, lookup_index, data_kind);
}
