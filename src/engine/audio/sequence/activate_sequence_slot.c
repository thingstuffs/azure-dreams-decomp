#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "engine/audio/spu.h"
#include "slus/data.h"
extern s32 audio_sequence_active[4];

/* Dispatches type-3 requests for active channels and marks the selected slot active. */
void activate_sequence_slot(s16 slot_index)
{
    SpuVoiceAttr_ request;
    SoundVoiceRecord *channel;
    s32 channel_index;
    s32 *channel_flags;
    SoundSequenceSlot *slots;

    channel_index = 0;
    audio_update_guard.value = 1;
    if (audio_voice_count[0] > 0) {
        channel_flags = audio_voice_masks;
        channel = audio_voice_records;
loop:
        if (channel->channel < 0x10U) {
            if (channel->active != 0) {
                s32 request_type;
                request_type = 3;
                request.mask = request_type;
                request.voice = *channel_flags;
                request.volume.left = channel->left_volume;
                request.volume.right = channel->right_volume;
                apply_spu_voice_attributes(&request);
            }
        }
        channel_flags++;
        channel++;
        {
            s32 channel_count = audio_voice_count[0];
            /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers. */
            do {
                channel_index++;
            } while (0);
            if (channel_index < channel_count)
                goto loop;
        }
    }
    slots = audio_sequence_slots;
    slots[slot_index].state = 1;
    audio_sequence_active[0] = 1;
    audio_update_guard.value = 0;
}
