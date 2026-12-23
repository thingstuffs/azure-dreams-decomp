#ifndef TOWN_PERSON_VARIANT_RENDER_OBJECT_G00684_H
#define TOWN_PERSON_VARIANT_RENDER_OBJECT_G00684_H
/* shared declarations for variant render object. */

#include "common.h"
#include "town/person/object_setup.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "town/person/position.h"
#include "engine/node.h"




struct IntVector3;

/* extern (function symbol used as callback) */




extern void *variant_object_sprite_sources[];

/* Functions defined in this file. */
void update_entity_relative_position(TownObjectRecord *entity, struct ObjectPosition *out_pos);
void invoke_object_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
#include "town/person.h"

#endif
