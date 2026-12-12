#ifndef TOWN_MAP_SOUND_SELECTION_G00648_H
#define TOWN_MAP_SOUND_SELECTION_G00648_H
/* Sound selection. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800C3884, CL:town/func_800C38D4, PD:town/engine:800D4244, PD:town/engine:800D4260. */

#include "common.h"
#include "engine/audio/data.h"
#include "slus/town_map_selection_data.h"
#include "town/map/saved_sound_data.h"
#include "town/map/sound_settings_data.h"

extern u16 fallback_sound_pairs[];
extern u8 D_800D0004[];
extern u8 D_80110004[];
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
/* Functions defined in this translation unit. */

#endif
