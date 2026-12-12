#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"

#ifndef NULL
#define NULL 0
#endif

/* Create an object and initialize its sound countdown. */
void create_value_object(s16 object_value) {
    ObjectNodeHeader *object;

    object = func_800373DC(2);
    if (object != NULL) {
        TimedSoundObject *sound = NODE_BODY(object);

        object->update_callback = D_8052FEDC;
        sound->timer = object_value;
    }
}
