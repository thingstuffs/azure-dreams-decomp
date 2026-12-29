#ifndef TOWN_MENU_OBJECT_CREATE_POSITIONED_SPRITE_OBJECT_G01142_H
#define TOWN_MENU_OBJECT_CREATE_POSITIONED_SPRITE_OBJECT_G01142_H
/* Emote sprites share initial X and Y speeds and select a Z speed for each launch. */

#include "common.h"
#include "town/menu/object_setup.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "shared/town_object.h"
#include "engine/node/allocation.h"





struct Dst;

struct Elem;

struct ObjectNodeHeader;



extern s32 emote_initial_xy_velocity[2];
extern s32 emote_launch_z_velocities[];


#endif
