#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 1 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_1_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 1, D_800D51F8, D_800D51FC, D_800D51C8, D_800D51D0);
}
