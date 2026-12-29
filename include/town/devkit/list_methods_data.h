#ifndef TOWN_DEVKIT_LIST_METHODS_DATA_H
#define TOWN_DEVKIT_LIST_METHODS_DATA_H

#include "common.h"
#include "town/devkit/flag_tables.h"
#include "town/devkit/host_services.h"
#include "town/scene/list_setup.h"


extern DevkitFlagPair devkit_flag_id_pairs[];
extern TownSpawnEntry *devkit_grid_scene_row_tables[];
extern s32 devkit_grid_list_busy_flag;
extern char devkit_grid_assert_format[];
extern char devkit_grid_assert_filename[];
extern s32 *devkit_grid_row_index_lookup[];
extern TownSceneListOwner *devkit_list_owner_ptr[3];

#endif
