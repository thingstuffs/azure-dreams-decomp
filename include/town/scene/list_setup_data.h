#ifndef TOWN_SCENE_LIST_SETUP_DATA_H
#define TOWN_SCENE_LIST_SETUP_DATA_H

#include "common.h"
#include "town/devkit/host_services.h"
#include "town/scene/list_setup.h"

extern char mode_list_assert_format[];
extern char mode_list_assert_filename[];
extern TownSceneListRow mode_two_scene_list_rows[];
extern TownSceneListRow *mode_list_scene_row_tables[];
extern s32 mode_list_entered_flag;

extern TownSceneListOwner *devkit_indexed_list_owner_pointer[];
extern TownSceneListOwner *devkit_setup_list_owner_ptr[];

extern DevkitServiceTable *fixed_record_list_assert_state_pointer[];
extern DevkitServiceTable *devkit_low_runtime_methods[];
extern TownSceneListOwner *fixed_record_list_owner_pointer[];

#endif
