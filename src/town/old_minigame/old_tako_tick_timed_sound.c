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
    if (state != TAKO_SOUND_START) {
        if (state != TAKO_SOUND_PLAYING) {
            return;
        }
    } else {
        old_minigame_SD_Call(AUDIO_TOWN_TAKO_TIMED);
        object->state++;
    }
    timer = --object->timer;
    if (timer <= 0) {

        old_minigame_SD_Call(AUDIO_TOWN_STOP_TAKO_TIMED);
        NODE_SET_REMOVE(object);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
