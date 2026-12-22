#ifndef TOWN_SCENE_FLAG_LIST_H
#define TOWN_SCENE_FLAG_LIST_H

#include "town/data.h"

typedef DevkitShopFlagLink SceneFlagListLink;

extern SceneFlagListLink scene_flag_list_links[];
extern SceneFlagListLink devkit_rejection_flag_ids[];

void shift_index_and_add_offset(void);
extern SceneFlagListLink scene_flag_links[];
extern u32 scene_packed_index;
extern u32 scene_packed_index_offset;

#endif
