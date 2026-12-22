#include "shared/entity.h"
#ifndef TOWN_MENU_OBJECT_ALLOCATE_AND_INITIALIZE_DISPLAY_OBJECT_G01137_H
#define TOWN_MENU_OBJECT_ALLOCATE_AND_INITIALIZE_DISPLAY_OBJECT_G01137_H
#include "town/menu/object.h"
struct LitMeshSprite;
struct TownObjectRecord;
#include "engine/node/registration.h"

/* Allocate and initialize display object. Shared declarations. */

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/vector.h"
#include "town/menu/window.h"
struct ObjectNodeHeader;

extern void D_800A2180(DoorDisplayBody *, ObjectPosition *, struct LitMeshSprite *);
extern void D_800A21EC(DoorDisplayBody *, ObjectPosition *, struct LitMeshSprite *);
#include "engine/graphics/lit_mesh_callback_data.h"
extern s32 D_800A2338;
extern s32 D_800A23D0;

/* Shared import declarations; data casts preserve each measured view. */


#endif
