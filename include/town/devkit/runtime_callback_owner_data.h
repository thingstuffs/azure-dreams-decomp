#ifndef TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H
#define TOWN_DEVKIT_RUNTIME_CALLBACK_OWNER_DATA_H

#include "common.h"
#include "town/scene/list_setup.h"

/* Callback owner in the 0x80700000-linked town devkit image. */
typedef struct {
    u8 pad60[0x60];
    void (*invoke)(s32 code);
    u8 pad64[4];
    void (*func68)(void *, void *, s32);
    u8 pad6C[8];
    void (*func74)(s32);
} DevkitRuntimeCallbacks;

extern DevkitRuntimeCallbacks *devkit_runtime_callback_owner[3];

extern s32 D_807003B0;
extern TownSceneListRow devkit_scene_list_rows[];
extern s32 devkit_entry_list_busy_flag[3];
extern u8 devkit_redraw_assert_format[16];
extern s32 * devkit_row_key_remap_table_ptr[];
extern u8 devkit_runtime_scene_entry_indices[];
typedef struct {
    u8 bytes[4];
} ByteTable;

typedef struct DevEntry {
    u16 code;
    u16 unk_02;
} DevEntry;

typedef struct DevSlot {
    s32 flags;
    s32 unk_04;
} DevSlot;

typedef struct {
    u8 bytes[4];
} WordBytes;

extern DevEntry D_80700724[];
extern DevSlot D_80700734[][2];
extern ByteTable devkit_callback_lookup_bytes;
extern WordBytes D_80700C04;

#endif
