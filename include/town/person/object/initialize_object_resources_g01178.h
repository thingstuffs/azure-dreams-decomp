#ifndef TOWN_PERSON_OBJECT_INITIALIZE_OBJECT_RESOURCES_G01178_H
#define TOWN_PERSON_OBJECT_INITIALIZE_OBJECT_RESOURCES_G01178_H
struct TownObjectRecord;
/* Initialize object resources. Shared declarations. */

#include "common.h"
#include "shared/entity_objects.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/map/camera.h"
#include "shared/vector.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"


extern s32 camera_chase_heading_entries[];
extern s32 *camera_chase_animation_lists[];
extern PersonDescriptor camera_chase_descriptor;
extern TownStateHandler camera_chase_state_handlers[];
extern TownIndexedHandler camera_chase_script_action_handlers[];
extern void D_800C5100(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
#include "engine/node/registration.h"
s32 D_800345B8(u8 *, ObjectPosition *, SpriteFrameState *);
#include "town/data.h"

/* Shared import declarations; data casts preserve each measured view. */
#include "town/person/object_setup.h"
#include "town/person.h"

/* Functions defined in this file. */

#endif
