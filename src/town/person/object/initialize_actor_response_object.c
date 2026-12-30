#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/data.h"

// Loads the response frames, clears the motion ID, sets install_actor_response_tables as handler and creates the preset object.
void init_actor_response_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, person_response_init_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = install_actor_response_tables;
    create_chappie_town_item(position);
}
