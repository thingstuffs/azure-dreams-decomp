#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/entity.h"

/* Sets the sequence volume and its fade target, 24 lower in mono and kept within 7 bits. */
void set_sequence_volume_and_target(s32 level) {
    s32 clamped_level;

    sound_sequence_task.fade_target = level;
    if (sound_playback_state.playback_flags & SOUND_MONO) {
        sound_sequence_task.fade_target = level - 0x18;
    }
    clamped_level = clamp_sound_value_to_seven_bits(sound_sequence_task.fade_target);
    sound_sequence_task.fade_target = clamped_level;
    sound_sequence_task.fade_level = clamped_level;
}
