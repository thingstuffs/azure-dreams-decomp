#include "engine/audio.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/audio_commands.h"



/* Select sound stream 0 in mode 1 and start its sequence. */
void load_first_sound_stream_and_play_sequence(void) {
    load_sound_stream_and_sound_set(0, 1);
    play_sound_if_enabled(AUDIO_PLAY_SEQUENCE);
}
