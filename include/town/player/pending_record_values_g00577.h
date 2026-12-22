#ifndef TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
#define TOWN_PLAYER_PENDING_RECORD_VALUES_G00577_H
/* Apply pending values to flagged player records. */

#include "common.h"
#include "shared/sprite_part_command.h"

typedef struct {
    u16 active;
    u16 pad;
    struct SpritePartCommand *data;
} TownRecord;

extern struct TownRecordDirectory {
    TownRecord ****records;
    s32 pad[2];
} reference_tile_record_directory_alias;

extern TownRecord ****loaded_town_resource_attributes;

extern s32 pending_record_value[3];

/* Functions defined in this file. */
TownRecord *get_town_record_by_index(s32 index);
void set_flagged_record_values(TownRecord *record, s32 entryValue);
#include "town/player.h"

#endif
