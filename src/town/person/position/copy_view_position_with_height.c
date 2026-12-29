#include "shared/entity_objects.h"
#include "town/person/position.h"
#include "town/menu/indexed_effect_vectors_g00583.h"

/* Copy X, Y and Z from view_reference_entity, adding town_target_height_offset to Z. */
void copy_view_position_with_height(TownObjectRecord *unused_object, ObjectPosition *position_out) {
    position_out->x.v = view_reference_entity.x.v;
    position_out->y.v = view_reference_entity.y.v;
    position_out->z.v = view_reference_entity.z.v + town_target_height_offset;
}
