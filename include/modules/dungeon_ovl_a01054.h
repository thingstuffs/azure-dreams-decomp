#ifndef DUNGEON_OVL_A01054_H
#define DUNGEON_OVL_A01054_H
#include "common.h"
#include "engine/node.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/position_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/status.h"
struct ObjectNodeHeader;

extern ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
extern u8 dragon_slot_c_direction_frames[];
extern u8 dragon_slot_c_sleep_direction_frames[];

/* Create an object, configure its parts and mode flags, and return its work area. */

void *func_80158854(s16 mode_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
#endif
