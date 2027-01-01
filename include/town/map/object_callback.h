#ifndef INCLUDE_TOWN_MAP_OBJECT_CALLBACK_H
#define INCLUDE_TOWN_MAP_OBJECT_CALLBACK_H

#include "common.h"
#include "town/map/body.h"

/* The range test and the outer-distance check alternate on each active map entry. */
typedef struct TownRangeEntry TownRangeEntry;
typedef s32 (*TownRangeCallback)(TownRangeEntry *);

struct TownRangeEntry {
    TownRangeCallback callback;
    s16 x;
    s16 y;
    s16 inner_range_x;
    s16 inner_range_y;
    s16 outer_range_x;
    s16 outer_range_y;
    s16 stream_index;
    s16 sequence_command;
    s16 required_flag;
    u8 pad_16[2];
};

struct ObjectPosition;
extern TownRangeEntry map_active_callbacks[];

s32 trigger_map_sequence_when_in_range(TownRangeEntry *entry);
s32 replay_map_sequence_on_leaving_range(TownRangeEntry *entry);

#include "town/map/town_map_calls.h"

#endif
