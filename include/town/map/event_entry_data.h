#ifndef TOWN_MAP_EVENT_ENTRY_DATA_H
#define TOWN_MAP_EVENT_ENTRY_DATA_H

#include "common.h"

/* Three adjacent eight-byte map entry records beginning at 0x800D1D1C. */
extern s32 town_map_primary_entry[2];
extern s32 town_map_secondary_entry[2];
extern s32 town_map_tertiary_entry[2];

extern s32 *town_current_event_entry_list[];
#endif
