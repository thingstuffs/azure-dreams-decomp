#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 27 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_27(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 27, D_800D5F98, D_800D5F9C, D_800D5F68, D_800D5F70);
}
