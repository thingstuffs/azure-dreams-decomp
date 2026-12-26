#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"


/* Create an object and initialize its sound countdown. */
void old_tako_create_timed_sound(s16 object_value) {
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node_800373DC(NODE_SPRITE);
    if (object != NULL) {
        TimedSoundObject *sound = NODE_BODY(object);

        object->update_callback = old_tako_tick_timed_sound;
        sound->timer = object_value;
    }
}
