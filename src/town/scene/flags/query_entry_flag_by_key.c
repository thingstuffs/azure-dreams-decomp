#include "common.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/scene/object.h"
#include "town/scene/position_entry.h"
#include "shared/object_flags.h"

#include "town/scene/flags/bitmap_test.h"

/* Look up an entry and query its associated flag. */
void query_entry_flag_by_key(ScenePositionEntry *entries, SceneObjectSet *set, s32 entry_key) {
    s16 selector = entries[find_entry_index_or_assert(entries, entry_key)].selector;

    test_object_bitmap_bit(((FlagTestTargetPair16 *)set->flag_dependencies)[selector].target_flag);
}
