#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 60 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_60_context(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 60, D_800D5EB0, D_800D5EB4, D_800D5E80, D_800D5E88);
}
