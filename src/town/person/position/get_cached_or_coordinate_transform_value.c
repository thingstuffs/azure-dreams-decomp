#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/entity_objects.h"
#include "town/scene/collision.h"

#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/person/position.h"

/* Return the current object's cached value or look it up at the town coordinates. */
s16 get_heading_from_face_or_player(TownObjectRecord *object, ObjectPosition *position)
{
    MovingCollider *state = &town_actor_control.collider;

    if (&object->collider.head == state->head.selected &&
        object == object_index_slots[object->slot].node + 0x20) {
        return selected_face_facing_angles[state->selected_face];
    }

    return get_heading_to_point(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position);
}
