#ifndef TOWN_DEVKIT_LIST_METHODS_DATA_H
#define TOWN_DEVKIT_LIST_METHODS_DATA_H

#include "common.h"
#include "town/devkit/host_services.h"
#include "town/scene/list_setup.h"

extern DevkitCachedServiceTable *devkit_list_methods[3];

extern TownSceneListRow devkit_rekey_scene_list_rows[];
extern s32 devkit_rekey_list_busy_flag;
extern u8 devkit_report_key_value_format[];
extern u8 devkit_report_kind_label[];
extern u8 devkit_report_mode_label[];
extern u8 devkit_rekey_assert_format[16];
extern u8 devkit_rekey_assert_filename[16];
extern u16 devkit_flag_id_pairs[][2];
extern TownSceneListRow *devkit_grid_scene_row_tables[];
extern s32 devkit_grid_list_busy_flag;
extern u8 devkit_grid_assert_format[];
extern u8 devkit_grid_assert_filename[];
extern s32 * devkit_rekey_row_index_lookup[];
extern s32 *devkit_grid_row_index_lookup[];
extern TownSceneListOwner *devkit_rekey_list_owner_ptr[3];
extern TownSceneListOwner *devkit_list_owner_ptr[3];

#endif
