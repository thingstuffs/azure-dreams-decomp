#ifndef TOWN_SCENE_IMAGE_LINKS_H
#define TOWN_SCENE_IMAGE_LINKS_H

#include "common.h"

struct InputRecord;
struct SceneObjectSet;

extern struct InputRecord vivian_scene_exit_map_change_input;
extern const char vivian_scene_dev_asset_path[];
s32 D_800160F8(struct SceneObjectSet *set, s32 choice_index);

#endif
