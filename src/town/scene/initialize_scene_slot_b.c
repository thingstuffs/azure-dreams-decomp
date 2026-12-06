#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 3 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_3(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 3, D_800D5D48, D_800D5D4C, D_800D5D18, D_800D5D20);
}
