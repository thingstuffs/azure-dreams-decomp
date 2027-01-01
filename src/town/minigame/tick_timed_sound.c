#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "slus.h"
#include "town/minigame.h"

/* Sends sound command 0x603, then, when the timer runs out, sends 0x1603 and marks the object for removal. */
void tick_timed_sound(TimedSoundObject *object) {
    s16 state;

    state = object->state;
    switch (state) {
    case TAKO_SOUND_START:
        SD_Call(AUDIO_TOWN_TAKO_TIMED);
        object->state++;
        /* Fall through to count the first tick. */
    case TAKO_SOUND_PLAYING:
        break;
    default:
        return;
    }

    object->timer--;
    if (object->timer <= 0) {
        SD_Call(AUDIO_TOWN_STOP_TAKO_TIMED);
        NODE_MARK_REMOVE(object);
    }
}
