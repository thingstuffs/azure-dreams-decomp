#ifndef TOWN_MENU_OBJECT_CREATE_POSITIONED_SPRITE_OBJECT_G01142_H
#define TOWN_MENU_OBJECT_CREATE_POSITIONED_SPRITE_OBJECT_G01142_H
/* Create positioned sprite object. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A9BA8. */

#include "common.h"
#include "town/menu/object_setup.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "records/Rec_D_80082D58.h"
#include "town/person/position.h"
#include "shared/town_object.h"





struct Dst;

struct Elem;

struct ObjectNodeHeader;



ObjectNodeHeader *allocate_list_node(s32, struct ObjectNodeHeader * *);
extern s32 emote_initial_xy_velocity;
extern void D_800A7360(TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);
extern s32 emote_launch_z_velocities[];
extern void unlink_node_if_registered(void *);

/* Shared import declarations; data casts preserve each measured view. */


#endif
