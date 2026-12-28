#include "engine/audio.h"
#include "common.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite.h"
#include "shared/audio_commands.h"



/* Selects sound stream 0x2A in mode 1 and starts its sequence. */
void play_floor_action_sound(void) {
    load_sound_stream_and_sound_set(0x2A, 1);
    play_sound_if_enabled(AUDIO_PLAY_SEQUENCE);
}
