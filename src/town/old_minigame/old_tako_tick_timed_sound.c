#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Plays the start sound once, counts down, plays the end sound and removes the node. */
void old_tako_tick_timed_sound(TimedSoundObject *object) {
    s16 state;
    s16 timer;

    state = object->state;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        SD_Call_80058F88(0x603);
        object->state++;
    }
    timer = --object->timer;
    if (timer <= 0) {
        u16 *flags;

        SD_Call_80058F88(0x1603);
        flags = &NODE_HEADER(object)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
