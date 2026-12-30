#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/entity_objects.h"
#include "shared/object_node.h"
#include "town/scene/collision.h"

#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/person/position.h"

/* For the selected collider and matching slot object, return the heading for the selected face. Otherwise calculate
 * the heading toward the player. */
s16 get_heading_from_face_or_player(TownObjectRecord *object, ObjectPosition *position) {
    MovingCollider *collider = &town_actor_control.collider;

    if (&object->collider.head == collider->head.selected &&
        object == NODE_BODY(object_index_slots[object->slot].node)) {
        return selected_face_facing_angles[collider->selected_face];
    }

    return get_heading_to_point(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position);
}
