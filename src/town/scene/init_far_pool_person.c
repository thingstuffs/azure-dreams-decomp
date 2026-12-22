#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 9 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_fur_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 9, fur_pool_state_handlers, fur_pool_script_action_handlers, fur_pool_animation_lists, fur_pool_descriptor);
}
