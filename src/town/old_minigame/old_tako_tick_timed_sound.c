#include "common.h"
#include "town/minigame.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"

/* Plays sound 0x603 once, counts down, then stops the sound and removes the node. */
void old_tako_tick_timed_sound(TimedSoundObject *object) {
    s16 state;
    s16 timer;

    state = object->state;
    if (state != 0) {
        if (state != 1) {
            return;
        }
    } else {
        old_minigame_SD_Call(AUDIO_TOWN_TAKO_TIMED);
        object->state++;
    }
    timer = --object->timer;
    if (timer <= 0) {
        u16 *flags;

        old_minigame_SD_Call(AUDIO_TOWN_STOP_TAKO_TIMED);
        flags = &NODE_HEADER(object)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
