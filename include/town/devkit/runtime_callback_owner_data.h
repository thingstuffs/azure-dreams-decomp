#ifndef TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H
#define TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H

#include "common.h"
#include "town/devkit/host_services.h"
#include "shared/town_lookup_data.h"
#include "town/scene/list_setup.h"

extern DevkitCachedServiceTable *devkit_runtime_callback_owner[3];

extern TownSceneListRow devkit_scene_list_rows[];
extern s32 devkit_entry_list_busy_flag;
extern u8 devkit_redraw_assert_format[16];
extern s32 * devkit_row_key_remap_table_ptr[];
extern u8 devkit_runtime_scene_entry_indices[];

typedef struct DevEntry {
    u16 code;
    u16 unk_02;
} DevEntry;

typedef struct DevSlot {
    s32 flags;
    s32 unk_04;
} DevSlot;

/* The flag tables of the devkit images linked at address zero. */
typedef struct TownFlagEntry {
    u16 value;
    u16 pad;
} TownFlagEntry;

typedef struct TownFlagTable {
    u8 pad_00[0xF10];
    u16 flag_pairs[2][2]; /* pair 1 is passed on */
    u8 pad_F18[0x10];
    TownFlagEntry entry[5];
} TownFlagTable;

typedef TownLookupList WordBytes;

extern TownLookupList devkit_callback_lookup_bytes;

#endif
