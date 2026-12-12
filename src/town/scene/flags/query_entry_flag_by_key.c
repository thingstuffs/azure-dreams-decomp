#include "common.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/scene/object.h"
#include "town/scene/position_entry.h"
#include "shared/object_flags.h"

s32 test_object_bitmap_bit(s32 flagIndex);

/* Look up an entry and query its associated flag. */
void query_entry_flag_by_key(ScenePositionEntry *entries, TownObjectSet *context, s32 entry_key) {
    s16 selector = entries[find_entry_index_or_assert(entries, entry_key)].selector;
    FlagTestTargetPair16 *pairs = (FlagTestTargetPair16 *)context->flag_dependencies;

    test_object_bitmap_bit(pairs[selector].target_flag);
}
