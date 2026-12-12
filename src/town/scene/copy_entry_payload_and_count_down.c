#include "common.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/collection.h"
#include "shared/object_node.h"

/* Copy an entry's 24-byte payload, decrement its count, and flag exhaustion. */
void copy_entry_payload_and_count_down(CollectionScoreFollower *entry, ObjectPosition *dst,
                                       struct SpriteFrameState *sprite) {
    u16 remaining;
    ObjectPosition *payload;

    func_8003EA54(sprite);
    payload = entry->motion;
    *dst = *payload;

    remaining = entry->remaining - 1;
    entry->remaining = remaining;
    if ((remaining << 16) <= 0) {
        u16 *flags = &NODE_HEADER(entry)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
    }
}
