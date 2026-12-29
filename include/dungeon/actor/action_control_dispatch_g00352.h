#ifndef DUNGEON_ACTOR_ACTION_CONTROL_DISPATCH_G00352_H
#define DUNGEON_ACTOR_ACTION_CONTROL_DISPATCH_G00352_H
/* Handlers that request the ending scene when its conditions hold, and otherwise read a level module. */

#include "common.h"
#include "shared/runtime_dispatch.h"
#include "slus.h"
#include "dungeon/level/sprite_bundle_data.h"

#include "shared/dungeon_floor.h"
extern u8 level_module_read_descriptor_a[];
#include "engine/cd.h"
extern char level_module_read_descriptor_b[];

void request_scene_or_reload_level_module_a(void);
void request_ending_scene_or_load_floor_module_b(void);

#endif
