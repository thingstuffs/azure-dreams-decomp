#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 11 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_11_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 11, D_800D79E0, D_800D79E4, D_800D79B0, D_800D79B8);
}
