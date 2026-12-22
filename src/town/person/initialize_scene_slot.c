#include "common.h"
#include "town/person.h"

#include "shared/object_node.h"

/* Registers the object in scene slot 18 using the four local setup tables. */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_18(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 18, okami_state_handlers, okami_script_action_handlers, okami_animation_lists, okami_descriptor);
}
