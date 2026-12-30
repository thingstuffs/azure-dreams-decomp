#include "common.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

#include "town/scene/collection.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Animates a follower at the actor's position and marks it for removal when its own countdown ends. */
void old_snowball_update_follower(SceneEffectCopyObject *follower, ObjectPosition *position,
                                       struct SpriteFrameState *sprite) {
    u16 remaining;
    ObjectPosition *source_position;

    old_minigame_advance_sprite_animation_and_textures(sprite);
    source_position = follower->source;
    *position = *source_position;

    remaining = --follower->timer;
    if ((remaining << 16) <= 0) {
        u16 *flags = &NODE_HEADER(follower)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
