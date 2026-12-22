#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/motion.h"

#include "town/data.h"
#include "town/scene/library_scene_data.h"

/* Returns the entry's generated result or a fallback selected by condition 0x50F. */
void *get_scene_result_or_fallback(TownObjectSet *entry, s32 unused, s32 result_arg) {
    if (get_script_flag_mask(entry->entry_flag) == 0) {
        return apply_entry_position(library_entry_fallback_response_entries, &library_lookup_context, entry, result_arg);
    }

    if (get_script_flag_mask(F_sbs07_pad24) != 0) {
        return library_pad24_response;
    }

    return library_entry_flag_set_response;
}
