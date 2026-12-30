#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/motion.h"

#include "town/data.h"
#include "town/scene/library_scene_data.h"
#include "town/scene/position_entries.h"

/* Returns the fallback result while the entry's flag is clear; once it is set, a response chosen by F_sbs07_pad24. */
u8 *select_library_response_by_flags(SceneObjectSet *set, s32 unused, s32 person_id) {
    if (get_script_flag_mask(set->entry_flag) == 0) {
        return update_entry_flags_and_get_response(library_entry_fallback_response_entries,
                                                   library_required_entry_flags, set, person_id);
    }

    if (get_script_flag_mask(F_sbs07_pad24) != 0) {
        return library_pad24_response;
    }

    return library_entry_flag_set_response;
}
