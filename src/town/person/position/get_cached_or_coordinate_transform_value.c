#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/entity_objects.h"
#include "town/scene/collision.h"

typedef struct {
    s32 unk0;
    void *object;
} ObjectEntry;

#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/person/position.h"

/* Return the current object's cached value or look it up at the town coordinates. */
s16 get_cached_or_coordinate_transform_value(TownObjectRecord *object, ObjectPosition *position)
{
    MovingCollider *state = &town_actor_control.collider;

    if (object == (void *)state->head.selected &&
        object == object_index_slots[object->slot].object + 0x20) {
        return selected_face_facing_angles[state->selected_face];
    }

    return clamp_transform_coordinate_deltas(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position);
}
