#include "common.h"
#include "town/person.h"
#include "town/scene.h"


/* Registers the object in scene slot 8 using the four local setup tables. */
#include "town/scene/object_slots.h"
#include "town/person/object.h"

void init_patty_pool_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    register_object_slot_with_tables(object, 8, patty_pool_state_handlers, patty_pool_script_action_handlers, patty_pool_animation_lists, patty_pool_descriptor);
}
