#include "town/scene/library_scene_data.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

#include "town/data.h"

/* While script flag F_sbs07_pad25 is clear, apply the fixed entry position to the slot; once it is set,
 * return the fixed response library_pad25_response. */
void *select_response_unless_sbs07_pad25(SceneObjectSet *set, s32 unused, s32 selection) {
    if (get_script_flag_mask(F_sbs07_pad25) == 0) {
        return apply_entry_position(&library_conditional_response_entries, library_lookup_context, set, selection);
    }
    return library_pad25_response;
}
