#ifndef TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H
#define TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H

#include "common.h"
#include "town/devkit/host_services.h"
#include "shared/town_lookup_data.h"
#include "town/scene/list_setup.h"

extern DevkitCachedServiceTable *devkit_runtime_callback_owner[3];

extern TownSpawnEntry devkit_scene_list_rows[];
extern s32 devkit_entry_list_busy_flag;
extern u8 devkit_redraw_assert_format[16];
extern s32 *devkit_row_key_remap_table_ptr[];
extern u8 devkit_runtime_scene_entry_indices[];

typedef struct DevSlot {
    s32 flags;
    s32 slot_value;
} DevSlot;

extern TownLookupList devkit_callback_lookup_bytes;

#endif
