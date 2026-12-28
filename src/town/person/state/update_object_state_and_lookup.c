#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "town/person/state.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Show the descriptor's entry list 5, clear the slot's motion ID, and store the computed heading. */
void turn_person_toward_face_or_player(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &apply_object_setup_update;
    object->heading = get_heading_from_face_or_player(object, position);
}
