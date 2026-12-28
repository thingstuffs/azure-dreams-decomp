#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/minigame/object.h"

#include "town/minigame/gym.h"

/* Set record and global flags when the linked value is zero. */
void remove_gym_text_when_gym_state_clears(TextGlyphBody *sprite_object) {
    GymState *controller = sprite_object->owner;

    if (controller->state == 0) {
        NODE_MARK_REMOVE(sprite_object);
    }
}
