#ifndef TOWN_OVL_629100_H
#define TOWN_OVL_629100_H
#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"
typedef void (*Callback)(u32);
extern u8 D_80017420[];
extern void *D_800174D4[];
#include "town/scene/hooks/init_sbs09_scene.h"
#include "town/scene/hooks/invoke_callback_and_set_shared_pointer_second.h"
void init_scene_camera_preset(void);
void init_scene_shared_buffer(void);
#include "modules/town_ovl_4d9100.h"
#endif
