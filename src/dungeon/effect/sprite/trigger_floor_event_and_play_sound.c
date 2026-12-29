#include "engine/audio.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/audio_commands.h"



/* Select stream 0 with sound set 1 and request sequence playback. */
void load_first_sound_stream_and_play_sequence(void) {
    load_sound_stream_and_sound_set(0, SOUND_SET_DUNGEON);
    play_sound_if_enabled(AUDIO_PLAY_SEQUENCE);
}
