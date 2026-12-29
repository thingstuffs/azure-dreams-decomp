#include "engine/audio.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/audio_commands.h"



/* Select stream 0x2A with sound set 1 and request sequence playback. */
void play_floor_action_sound(void) {
    load_sound_stream_and_sound_set(0x2A, SOUND_SET_DUNGEON);
    play_sound_if_enabled(AUDIO_PLAY_SEQUENCE);
}
