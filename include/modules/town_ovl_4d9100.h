#ifndef TOWN_OVL_4D9100_H
#define TOWN_OVL_4D9100_H
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
extern char D_800173FC[];
extern char *D_80017494;
#include "town/scene/hooks/init_sbs09_scene.h"
#include "town/scene/hooks/invoke_callback_and_set_shared_pointer_second.h"
void init_scene_camera_preset(void);
void init_scene_shared_buffer(void);
void init_keima2_scene(void *callback_arg);
void init_sbs48_scene_flags(void);
s32 lacks_town_pair_entry(void);
#endif
