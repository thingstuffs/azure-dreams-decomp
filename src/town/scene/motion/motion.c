#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

/* Step the record's two-state timer, raising the finished bit when it runs out. */
void play_timed_sound_sequence(TimedSoundObject *object) {
    s16 state;
    u16 timer;

    state = object->state;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        func_80058F88(0x603);
        object->state++;
    }
    timer = --object->timer;
    if ((timer << 0x10) <= 0) {
        u16 *flags;

        func_80058F88(0x1603);
        flags = &NODE_HEADER(object)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
    }
}
