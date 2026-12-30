#include "common.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/object_node.h"

/* Adds velocity to all three position coordinates for active nodes with flag 0x8. */
void integrate_active_node_vectors(void) {
    ObjectNodeHeader *node = active_node_list_head;

    if (node != NULL) {
        do {
            if (node->flags & NODE_INTEGRATE_MOTION) {
                ObjectPosition *pos = node->position;
                pos->x.v += pos->velocity_x.v;
                pos->y.v += pos->velocity_y.v;
                pos->z.v += pos->velocity_z.v;
            }
            node = node->next;
        } while (node != NULL);
    }
}
