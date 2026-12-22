#ifndef TOWN_SCENE_FLAG_LIST_H
#define TOWN_SCENE_FLAG_LIST_H

#include "town/data.h"

typedef DevkitShopFlagLink SceneFlagListLink;

extern SceneFlagListLink scene_flag_list_links[];

void shift_index_and_add_offset(void);

#endif
