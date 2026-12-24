#include "common.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/collection.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"

/* Copy an entry's 24-byte payload, decrement its count, and flag exhaustion. */
void copy_entry_payload_and_count_down(CollectionScoreFollower *follower, ObjectPosition *position,
                                       struct SpriteFrameState *sprite) {
    u16 remaining;
    ObjectPosition *payload;

    advance_sprite_animation_and_textures_8003EA54(sprite);
    payload = follower->motion;
    *position = *payload;

    remaining = --follower->remaining;
    if ((remaining << 16) <= 0) {
        u16 *flags = &NODE_HEADER(follower)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= 0x8000;
    }
}
