#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 68 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_68(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 68, D_800D64C0, D_800D64C4, D_800D6490, D_800D6498);
}
