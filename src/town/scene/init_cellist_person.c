#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 37 using the four local setup tables. */
#include "town/scene/object_slots.h"

void init_cellist_person(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 37, D_800D7CAC, D_800D7CB0, D_800D7C7C, D_800D7C84);
}
