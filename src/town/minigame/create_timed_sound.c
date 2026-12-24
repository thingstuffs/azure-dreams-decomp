#include "shared/object_node.h"
#include "town/minigame.h"
#include "common.h"

/* Allocate a type 2 object and set its sound callback and countdown. */
void create_timed_sound(s16 timer) {
    ObjectNodeHeader *object;
    TimedSoundObject *sound;

    object = allocate_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        object->update_callback = tick_timed_sound;
        sound = NODE_BODY(object);
        sound->timer = timer;
    }
}
