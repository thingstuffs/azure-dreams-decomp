#ifndef TOWN_MAP_TOWN_MAP_SET_G01113_H
#define TOWN_MAP_TOWN_MAP_SET_G01113_H
#include "engine/node/registration.h"

struct ObjectNodeHeader;
/* Town map set. Shared declarations. */

#include "common.h"
#include "town/map/body.h"
#include "slus/town_map_selection_data.h"
#include "town/map/link_slots_data.h"
#include "shared/sprite_frame_state.h"
struct ObjectNodeHeader;

struct WindowModel;

#include "engine/window/params.h"

#include "engine/object.h"
#include "engine/scene.h"
#include "engine/node.h"
#include "town/map/state_data.h"


/* Shared import declarations; data casts preserve each measured view. */

/* Functions defined in this file. */
s32 town_map_set(u8 *entries, s32 entry_count);
#include "town/map/town_map_calls.h"
void initialize_town_map_object_state(s32 type_id, TownMapBody *parent, struct ObjectNodeHeader *object, struct WindowModel *model);

#endif
