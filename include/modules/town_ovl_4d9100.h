#ifndef TOWN_OVL_4D9100_H
#define TOWN_OVL_4D9100_H
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/arcade/mole_scene_setup_and_best_score.h"
#include "town/scene/bowling/init_sbs12_scene.h"
void init_scene_camera_preset(void);
void install_sbs44_object_sets(void);
void init_keima2_scene(void);
void init_sbs48_scene_flags(void);
s32 is_base_player_home_absent(void);
#endif
