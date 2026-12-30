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

/* Keep the sprite ahead of its parent and 26 units above it. Unlink it and request removal if the parent's two
 * animation references no longer both use owner_followed_heading_entries. */
void place_at_linked_object_offset(TownObjectRecord *object, ObjectPosition *out_pos) {
    TownObjectRecord *linked_object = object->parent;
    ObjectPosition *base_pos = NODE_HEADER(linked_object)->position;

    if (check_actor_uses_owner_followed_headings(linked_object) == 0) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    out_pos->x.v = base_pos->x.v + rsin(object->parent->heading) * 0x140;
    out_pos->y.v = base_pos->y.v + rcos(object->parent->heading) * 0x140;
    out_pos->z.v = base_pos->z.v + 0xFFE60000;
}
