#ifndef TOWN_MAP_SOUND_SELECTION_G00648_H
#define TOWN_MAP_SOUND_SELECTION_G00648_H
/* Sound selection. */

#include "common.h"
#include "engine/audio/data.h"
#include "slus/town_map_selection_data.h"
#include "town/map/saved_sound_data.h"
#include "town/map/sound_settings_data.h"

extern u16 fallback_sound_pairs[];
extern s16 town_sound_selection_scratch[];
#include "town/map.h"
#include "slus.h"
/* Each reserve routine writes one pair or both. A value of -1 leaves a slot unset. */
typedef struct TownPendingSound {
    s16 sound_effect_bank;
    s16 sound_command;
    s16 stream_index;
    s16 sequence_command;
} TownPendingSound;

extern TownPendingSound town_pending_sound;
extern s16 town_sound_selection[];
extern s16 town_sound_command[];
extern s16 town_stream_index[];
extern s16 town_sequence_command[];

/* Negative town sound values control slot overrides and music selection. */
enum TownSoundControl {
    TOWN_SOUND_CLEAR = -5, /* Clear both the pending override and its active sound slot */
    TOWN_SOUND_UNSET = -1, /* Leave a pending slot unused or skip an absent bank, command, stream or sequence */
};

/* Indices in the scratch, active and saved town sound arrays identify four halfwords. */
enum TownSoundSlot {
    TOWN_SOUND_BANK = 0, /* Select the sound effect bank to load for this map */
    TOWN_SOUND_COMMAND = 1, /* Send the separate sound command after updating music playback */
    TOWN_SOUND_STREAM = 2, /* Select the stream and load its sound set when it changes */
    TOWN_SOUND_SEQUENCE = 3, /* Sequence command, sent with a stream or without one */
};

#endif
