#include "town/scene/library_scene_data.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

#include "town/data.h"

/* While F_sbs07_pad25 is clear, update the entry flags and return the response for the selection. Once set, return
 * library_pad25_response. */
u8 *select_library_response_by_sbs07_pad25(SceneObjectSet *set, s32 unused, s32 selection) {
    if (get_script_flag_mask(F_sbs07_pad25) == 0) {
        return update_entry_flags_and_get_response(library_conditional_response_entries, library_required_entry_flags,
                                                   set, selection);
    }
    return library_pad25_response;
}
