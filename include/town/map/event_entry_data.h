#ifndef TOWN_MAP_EVENT_ENTRY_DATA_H
#define TOWN_MAP_EVENT_ENTRY_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

/* Three adjacent eight-byte map entry records beginning at 0x800D1D1C. */
extern CdReadCommand town_map_primary_entry;
extern CdReadCommand town_map_secondary_entry;
extern CdReadCommand town_map_tertiary_entry;

extern CdReadCommand *town_current_event_entry_list[];
#endif
