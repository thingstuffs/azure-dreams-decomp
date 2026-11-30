#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 4 using the four local setup tables. */
#include "town/scene/object_slots.h"

void init_mother_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 4, D_800D603C, D_800D6048, D_800D600C, D_800D6014);
}
