#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 8 using the four local setup tables. */
#include "town/scene/object_slots.h"

void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 8, D_800D7A54, D_800D7A58, D_800D7A24, D_800D7A2C);
}
