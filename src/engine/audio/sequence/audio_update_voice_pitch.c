#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"

/* Sends the voice's pitch to the SPU when modulation or bend calls for it or it is forced; drops vibrato once the
 * voice is off. */
void audio_update_voice_pitch(SoundVoiceRecord *voice, s32 force_update) {
    s32 pitch_offset;
    s32 packed_pitch;
    s32 pitch_adjustment;
    AudioChannelControl *channel;
    s32 base_pitch;
    s32 coarse_pitch;
    s32 *mask_or_table;
    s32 *voice_masks;
    channel = audio_channel_controls + voice->channel;
    if ((voice->tremolo_target_depth != 0) || (voice->vibrato_target_depth != 0) ||
        (channel->modulation != 0) || (channel->portamento_time != 0) ||
        (channel->pitch_bend != voice->last_pitch_bend) || (force_update != 0)) {
        voice->last_pitch_bend = channel->pitch_bend;
        pitch_offset = (u16)voice->vibrato_offset + ((u16)channel->vibrato_offset + (u16)channel->portamento_offset);
        pitch_adjustment = audio_compute_pitch_bend_offset(voice, channel->pitch_bend);
        voice_masks = audio_voice_masks;
        base_pitch = (voice->base_note << 7) + pitch_adjustment;
        audio_voice_request.mask = SPU_VOICE_NOTE | SPU_VOICE_SAMPLE_NOTE;
        mask_or_table = voice_masks + voice->index;
        packed_pitch = pitch_offset + base_pitch;
        coarse_pitch = (s16)packed_pitch >> 7;
        packed_pitch &= SPU_FINE_NOTE_MAX;
        audio_voice_request.voice = *mask_or_table;
        coarse_pitch <<= 8;
        packed_pitch |= coarse_pitch;
        if (voice->center_fine != 0) {
            audio_voice_request.sample_note = ((voice->center_note - 1) << 8) |
                                              (SPU_FINE_NOTE_MAX - voice->center_fine);
        } else {
            audio_voice_request.sample_note = voice->center_fine | (voice->center_note << 8);
        }
        audio_voice_request.note = packed_pitch;
        SpuSetVoiceAttr(&audio_voice_request);
    }
    if (voice->vibrato_target_depth != 0) {
        mask_or_table = audio_voice_masks;
        if (SpuGetKeyStatus(mask_or_table[voice->index]) != SPU_OFF) return;
        voice->vibrato_target_depth = 0;
        voice->vibrato_offset = 0;
    }
}
