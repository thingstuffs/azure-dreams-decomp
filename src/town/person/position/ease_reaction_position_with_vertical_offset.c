#include "shared/entity.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/object_node.h"
#include "shared/position_views.h"
#include "town/person/position.h"
#include "town/person.h"

/* Decrement the lifetime and ease the position toward the target with a vertical offset. */
void ease_reaction_position_with_vertical_offset(TownObjectRecord *object, ObjectPosition *position) {
    s32 z_delta;
    ObjectNodeHeader *target_node;
    s32 x_delta;
    s32 y_delta;

    object->timer--;
    if (object->timer <= 0) {
        start_reaction_move_toward_target(object);
        return;
    }
    target_node = &scene_object_list_anchor;
    x_delta = target_node->position->x.w.i -
              position->x.w.i;
    position->x.w.i += x_delta / 4;
    y_delta = target_node->position->y.w.i -
              position->y.w.i;
    position->y.w.i += y_delta / 4;

    z_delta = position->z.w.i;
    z_delta += 0xD0;
    z_delta = target_node->position->z.w.i - z_delta;
    position->z.w.i += z_delta / 4;
}
