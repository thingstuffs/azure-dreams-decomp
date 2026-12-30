#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/data.h"
#include "engine/audio.h"
#include "engine/cd.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/gpu_scratch_data.h"
#include "engine/cd_commands.h"

/*
 * Skips an already loaded bank; otherwise drains audio work, loads both descriptor payloads
 * through CD, installs the scratch sound payload, and requests the slot load. Services audio
 * commands and waits until the bank channel reports availability.
 */
void audio_load_sound_effect_bank(s16 record_id) {
    SoundEffectBankDescriptor *record;
    s16 slot;
    u8 *processed_id;
    s32 ready_value;
    s32 available;

    record = &sound_effect_bank_descriptors[record_id];
    slot = record->bank_slot - 1;
    processed_id = &sound_effect_loaded_record_ids[slot];
    if (*processed_id != record_id + 1) {
        drain_audio_commands_and_service_channels();
        *processed_id = record_id + 1;
        DrawSync(GPU_SYNC_WAIT);
        gpu_scratch_write_pointer = gpu_scratch_buffer_base;
        Control_CD(CdlReadN, record->header_read, NULL);
        Control_CD(CdlReadN, record->body_read, NULL);
        drain_cd_command_queue();
        ready_value = 1;
        set_sound_payload_slot(gpu_scratch_buffer_base);
        SD_Call(((AUDIO_FIRST_EFFECT_BANK_BIT << slot) | AUDIO_LOAD_BANK_GROUP) & 0xFFFF);
        drain_audio_commands_and_service_channels();
        do {
            available = is_sound_bank_loaded(record->bank_slot);
        } while (available != ready_value);
    }
}
