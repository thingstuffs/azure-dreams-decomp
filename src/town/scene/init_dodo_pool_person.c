#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 12 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_vivian_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 12, D_800D796C, D_800D7970, D_800D793C, D_800D7944);
}
