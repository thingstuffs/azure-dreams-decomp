#include "common.h"
#include "engine/node/registration.h"
#include "shared/object_flags.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "shared/object_node.h"
#include "sdk/libgte.h"
#include "town/person.h"
#include "engine/node.h"

/* Computes an offset position from the linked object, flagging failed validation. */
void place_at_linked_object_offset(TownObjectRecord *object, ObjectPosition *out_pos)
{
    TownObjectRecord *linked_object = object->parent;
    ObjectPosition *base_pos = NODE_HEADER(linked_object)->position;

    if (check_actor_data_references_match(linked_object) == 0) {
        unlink_node_if_registered(object);
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    out_pos->x.v = base_pos->x.v + rsin(object->parent->heading) * 0x140;
    out_pos->y.v = base_pos->y.v + rcos(object->parent->heading) * 0x140;
    out_pos->z.v = base_pos->z.v + (s32)0xFFE60000;
}
