#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"

/* Element of D_80084960 stat/entity table, stride 0x9C (156) bytes.
   Layout reconciled with src/w_80056A08.c (same TU family). */

/* Element of D_80085458 table, stride 0x78 (120) bytes.
   Layout reconciled with src/w_80056A08.c (same TU family). */
extern AudioChannelControl audio_channel_controls[16];

extern void audio_update_voice_vibrato(SoundVoiceRecord *envelope);

/*
 * Steps oscillation and ramps for all 16 audio channels, then updates vibrato, tremolo, and pitch
 * for voices whose channel index is below 16.
 */
void sound_update_voice_modulation_slots(void) {
    AudioChannelControl *entity;
    s32 slot;

    for (slot = 0, entity = audio_channel_controls; slot < 0x10; slot++, entity++) {
        sound_step_bipolar_oscillation(entity);
        sound_step_clamped_signed_ramp(entity);
    }

    for (slot = 0; slot < audio_voice_count[0]; slot++) {
        if ((u16)audio_voice_records[slot].channel < 0x10) {
            audio_update_voice_vibrato(&audio_voice_records[slot]);
            audio_update_voice_tremolo(&audio_voice_records[slot]);
            audio_update_voice_pitch(&audio_voice_records[slot], 0);
        }
    }
}
