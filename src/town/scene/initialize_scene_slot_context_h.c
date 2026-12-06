#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 59 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_59_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 59, D_800D63EC, D_800D63F0, D_800D63BC, D_800D63C4);
}
