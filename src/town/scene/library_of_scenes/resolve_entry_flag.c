#include "common.h"

#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Return the mask of the repeat flag selected by the keyed entry. */
s32 resolve_entry_flag(ScenePositionEntry *entries, SceneObjectSet *set, s32 entry_key) {
    s32 flag_index;

    flag_index = entries[find_eight_byte_entry_or_assert(entries, entry_key)].flag_row_index;
    return get_script_flag_mask(set->flag_dependencies[flag_index].repeat_flag);
}
