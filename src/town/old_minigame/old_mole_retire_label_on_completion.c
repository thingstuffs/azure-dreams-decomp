#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Retire a waiting label once the controller marks the scene complete. */
void old_mole_retire_label_on_completion(TextGlyphBody *label) {
    FallingSceneController *owner;

    owner = label->owner;
    if (label->state == 0) {
        if (owner->flags & MOLE_GAME_OVER) {
            u16 *flags = &NODE_HEADER(label)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
