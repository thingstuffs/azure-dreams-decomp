#ifndef TOWN_PERSON_OBJECT_CARRIED_AND_PLACED_VARIANT_SPRITES_H
#define TOWN_PERSON_OBJECT_CARRIED_AND_PLACED_VARIANT_SPRITES_H
/* Sprite sources and updates for variant objects and children that follow their parents. */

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

extern void *variant_object_sprite_sources[];

void update_entity_relative_position(TownObjectRecord *entity, struct ObjectPosition *position,
                                     struct SpriteFrameState *unused_sprite);
void invoke_object_handler(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
#include "town/person.h"

#endif
