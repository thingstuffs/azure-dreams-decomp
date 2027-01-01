#include "common.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/scene/object.h"
#include "town/scene/position_entry.h"
#include "shared/object_flags.h"

#include "town/scene/flags/bitmap_test.h"

/* Test the target flag of the pair selected by the keyed entry and discard the result. */
void query_entry_flag_by_key(ScenePositionEntry *entries, FlagPairObjectSet *set, s32 entry_key) {
    s16 selector = entries[find_entry_index_or_assert(entries, entry_key)].flag_row_index;

    test_event_flag_bit(set->flag_pairs[selector].target_flag);
}
