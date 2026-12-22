#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/sequence.h"
#include "slus.h"
#include "slus/data.h"

/* D_80085458: 120-byte voice records. [64] below preserves the old addressing
 * view, not a proven allocation extent. Every active walk uses audio_voice_count;
 * the captured active domain is 24. Never enumerate it using sizeof. */

/* 24 voices, one per SPU voice: the .bss records fill 0x80085458..0x80085F97 (24 * 0x78) up to
 * audio_update_guard, the masks are 1 << 0 .. 1 << 23, and set_audio_entry_count rejects counts above 24. */
/* audio_channel_controls[11], declared alone: indexing the table loads its address first. */
extern AudioChannelControl audio_reset_channel_control_alias;

/* Resets global state, re-registers active slots, and initializes the shared request with their combined flags. */
void audio_reset_all_voices(void) {
    s32 slot;
    s32 all_flags;
    s32 slot_flags;

    audio_reset_sequence_tracks_and_channels();

    all_flags = 0;
    for (slot = 0; slot < audio_voice_count; slot++) {
        audio_voice_records[slot].index = slot;
        audio_voice_records[slot].active = 0;
        audio_voice_records[slot].unk_18 = 0x40;
        audio_voice_records[slot].last_pitch_bend = 0x40;
        audio_voice_records[slot].unk_74 = 0x40;
        slot_flags = audio_voice_masks[slot];
        sound_reset_indexed_voice_envelope(slot);
        all_flags |= slot_flags;
        SpuSetKey(0, slot_flags);
    }

    audio_reset_channel_control_alias.unk_0C = 0x7F;
    audio_reset_channel_control_alias.unk_04 = 0x40;
    audio_reset_channel_control_alias.f18 = 0;
    audio_reset_channel_control_alias.f1C = 0x40;
    audio_reset_channel_control_alias.unk_14 = 0x7F;
    audio_reset_channel_control_alias.f20 = 0x7F;
    audio_reset_channel_control_alias.f24 = 0x7F;
    audio_reset_channel_control_alias.vibrato_rate = 0;
    audio_reset_channel_control_alias.f94 = 0;
    audio_reset_channel_control_alias.portamento_time = 0;
    SpuSetKey(0, all_flags);
}
