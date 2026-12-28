#include "shared/object_index_slots.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "town/person/object.h"

void register_object_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    register_node_if_unregistered(object, project_sprite_chain);
    object_index_slots[object->slot].motion_id = 0;
    reset_person_animation_and_script_handler(object, position, sprite);
}
