#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/transition_slots.h"
#include "engine/audio.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/data.h"

/* Resets transition slots, sprite caches and log flags, then loads the starting sound stream and effect bank. */
void reset_runtime_slots_and_load_sounds(void) {
    SpriteFrameState **sprite_slots;
    s32 word_index;

    zero_words(runtime_transition_slots, 0x10);
    zero_words(vram_row_upload_cache, 0x80);

    sprite_slots = sprite_resource_pointer_slots;
    for (word_index = 3; word_index >= 0; word_index--) {
        sprite_slots[word_index] = NULL;
    }

    GAME_STATE->log.head.flags = 0;

    invalidate_monster_status_cache();
    load_sound_stream_and_sound_set(0x2A, SOUND_SET_TOWN);
    audio_load_sound_effect_bank(0);
}
