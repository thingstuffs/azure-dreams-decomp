#ifndef TOWN_SCENE_LIST_SETUP_DATA_H
#define TOWN_SCENE_LIST_SETUP_DATA_H

#include "common.h"
#include "town/scene/list_setup.h"

extern TownSceneListOwner *devkit_indexed_list_owner_pointer[];
extern TownSceneListOwner *devkit_setup_list_owner_ptr[];

/* Both list loaders report a repeated setup and then request exit. */
typedef struct TownState {
    u8 pad_00[0x64];
    void (*report)(const u8 *, const u8 *, s32);
    u8 pad_68[8];
    void (*request_exit)(s32);
} TownState;

extern TownState *fixed_record_list_assert_state_pointer[];
extern TownState *D_00001040[];

#endif
