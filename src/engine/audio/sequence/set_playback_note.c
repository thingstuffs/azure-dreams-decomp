#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/entity.h"

/* Sets the sequence volume and its fade target, 24 lower in mono and kept within 7 bits. */
void set_sequence_volume_and_target(s32 note) {
    s32 clamped_note;

    sound_sequence_task.fade_target = note;
    if (sound_playback_state.flags00 & SOUND_MONO) {
        sound_sequence_task.fade_target = note - 0x18;
    }
    clamped_note = clamp_sound_value_to_seven_bits(sound_sequence_task.fade_target);
    sound_sequence_task.fade_target = clamped_note;
    sound_sequence_task.fade_level = clamped_note;
}
