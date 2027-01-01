#ifndef TOWN_MAP_TOWN_SOUND_SELECTION_H
#define TOWN_MAP_TOWN_SOUND_SELECTION_H
/* Sound selection. */

#include "common.h"
#include "engine/audio/data.h"
#include "slus/town_map_selection_data.h"
#include "town/map/saved_sound_data.h"
#include "town/map/sound_settings_data.h"

extern u16 fallback_sound_pairs[];
extern struct TownPendingSound town_sound_selection_scratch;
#include "town/map.h"
#include "slus.h"
/* Each reserve routine writes one pair or both. A value of -1 leaves a slot unset. */
typedef struct TownPendingSound {
    s16 sound_effect_bank; /* bank to load for the map */
    s16 sound_command; /* sent after updating music playback */
    s16 stream_index; /* load the stream and its sound set on change */
    s16 sequence_command; /* sent with or without a stream */
} TownPendingSound;

extern TownPendingSound town_pending_sound;
extern TownPendingSound town_sound_selection;
extern s16 town_sound_command[];
extern s16 town_stream_index[];
extern s16 town_sequence_command[];

/* Negative town sound values control slot overrides and music selection. */
enum TownSoundControl {
    TOWN_SOUND_CLEAR = -5, /* Clear both the pending override and its active sound slot */
    TOWN_SOUND_UNSET = -1, /* Leave a pending slot unused or skip an absent bank, command, stream or sequence */
};

#endif
