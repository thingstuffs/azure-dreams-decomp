#ifndef ENGINE_AUDIO_DATA_H
#define ENGINE_AUDIO_DATA_H

#include "common.h"

typedef struct SoundEffectBankDescriptor {
    s16 bank_slot;
    s16 pad_02;
    void *body_read;
    void *header_read;
} SoundEffectBankDescriptor;

extern SoundEffectBankDescriptor sound_effect_bank_descriptors[];
extern u8 sound_effect_loaded_record_ids[];
extern void *audio_selection_record_pointers[][16];

/* The samples of each sound bank as read from the disc; they go to the sound memory when the bank is loaded. */
extern void *audio_bank_owner_payloads[];

/* Resident flag that keeps the current music during scene transitions. */
extern s8 scene_music_hold;
extern u8 dungeon_music_restart_pending;

/* Per-slot active flags and per-slot sequence format words (sized: addressed through the full-size path). */
extern s32 audio_sequence_active[4];
extern s32 audio_sequence_format;

/* Stream requests issued since the last status reset (extent left open: both users address it in full). */
extern s32 audio_stream_request_count[];

/* The sound bank or sequence data in main memory that the next load command hands to the sound slots. */
void *read_sound_payload_slot(void);
void set_sound_payload_slot(void *payload);

#endif
