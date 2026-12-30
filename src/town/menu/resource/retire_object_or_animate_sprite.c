#include "common.h"
#include "engine/node/registration.h"
#include "slus/imports.h"
#include "shared/town_object.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town.h"
#include "town/menu.h"
#include "engine/node.h"

/* Unlinks and marks an object on a nonzero bounds classification; otherwise advances its sprite animation. */
void retire_object_or_animate_sprite(TownObjectRecord *object, ObjectPosition *position,
                                     struct SpriteFrameState *sprite) {
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    } else {
        advance_sprite_animation_and_textures(sprite);
    }
}
