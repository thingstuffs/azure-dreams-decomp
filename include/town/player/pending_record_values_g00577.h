#ifndef TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
#define TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
/* Apply pending values to flagged player records. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A8BC8, CL:town/func_800A8C3C, CL:town/func_800A8C68, PD:town/engine:80100E2C. */

#include "common.h"

typedef struct {
    u16 active;
    u16 pad;
    u32 data;
} TownRecord;

extern struct TownRecordDirectory {
    TownRecord ****records;
    s32 pad[2];
} reference_tile_record_directory_alias;

extern TownRecord ****loaded_town_resource_attributes;

extern s32 pending_record_value[3];

/* Functions defined in this translation unit. */
TownRecord *get_town_record_by_index(s32 index);
void set_flagged_record_values(TownRecord *record, s32 entryValue);
#include "town/player.h"

#endif
