#ifndef TOWN_DEVKIT_LIST_METHODS_DATA_H
#define TOWN_DEVKIT_LIST_METHODS_DATA_H

#include "common.h"

/* Devkit list owner: callbacks at +0x68 and +0x74. */
typedef struct {
    u8 pad68[0x68];
    void (*func68)(void *, void *, s32);
    u8 pad6C[8];
    void (*func74)(s32);
} DevkitListMethods;

extern DevkitListMethods *devkit_list_methods[3];

extern u8 devkit_rekey_scene_list_rows[16];
extern s32 devkit_rekey_list_busy_flag[3];
extern u8 devkit_report_key_value_format[];
extern u8 devkit_report_kind_label[];
extern u8 devkit_report_mode_label[];
extern u8 devkit_rekey_assert_format[16];
extern u8 devkit_rekey_assert_filename[16];
extern u8 D_807009B8[];
extern s32 D_807009E4[];
extern s32 devkit_grid_scene_row_tables[];
extern s32 devkit_grid_list_busy_flag;
extern u8 devkit_grid_assert_format[];
extern u8 devkit_grid_assert_filename[];
extern s32 * devkit_rekey_row_index_lookup[];
extern s32 *devkit_grid_row_index_lookup[];
typedef struct Func808816D8Owner {
    u8 pad10[0x10];
    u8 *data;
} Func808816D8Owner;
extern Func808816D8Owner *devkit_rekey_list_owner_ptr[3];
extern Func808816D8Owner *devkit_list_owner_ptr[3];

#endif
