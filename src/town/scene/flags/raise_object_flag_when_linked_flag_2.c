#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"

/* Retire a waiting label once the controller marks the scene complete. */
void raise_object_flag_when_linked_flag_2(FallingSceneLabel *label) {
    FallingSceneController *owner;

    owner = label->owner;
    if (label->state == 0) {
        if (owner->flags & 2) {
            u16 *flags = &NODE_HEADER(label)->flags;
            *flags |= 0x8000;
            scene_object_flags |= 0x8000;
        }
    }
}
