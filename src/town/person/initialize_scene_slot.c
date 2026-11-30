#include "common.h"
#include "town/person.h"

#include "shared/object_node.h"

/* Registers the object in scene slot 18 using the four local setup tables. */
#include "town/person/object_slots.h"

void initialize_scene_slot_18(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 18, D_800D67A0, D_800D67A4, okami_animation_lists, D_800D6778);
}
