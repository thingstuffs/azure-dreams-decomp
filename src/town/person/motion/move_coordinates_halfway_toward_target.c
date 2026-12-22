#include "common.h"
#include "shared/entity_objects.h"
#include "town/person/motion.h"
#include "town/person.h"
#include "town/person/position.h"
#include "shared/object_index_slots.h"

/* Move coordinates halfway toward the target and advance state when the timer expires. */
void move_coordinates_halfway_toward_target(TownObjectRecord *object, ObjectPosition *position) {
    s32 target;
    s32 current_x;
    s32 current_y;
    u16 timer;

    target = view_reference_entity.x.v;
    current_x = position->x.v;
    position->x.v = current_x + ((target - current_x) / 2);
    target = view_reference_entity.y.v;
    current_y = position->y.v;
    position->y.v = current_y + ((target - current_y) / 2);

    object->timer--;
    if ((s16)object->timer <= 0) {
        object->handler = copy_view_position_with_height;
        object_index_slots[object->slot].active = 0;
    }
}
