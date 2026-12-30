#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/scene/object.h"
#include "town/devkit/old_minigame_imports.h"


/* Schedule sound 0x603 to start on the first update and stop when the supplied countdown expires. */
void old_tako_create_timed_sound(s16 timer) {
    ObjectNodeHeader *object;

    object = old_minigame_allocate_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        TimedSoundObject *sound = NODE_BODY(object);

        object->update_callback = old_tako_tick_timed_sound;
        sound->timer = timer;
    }
}
