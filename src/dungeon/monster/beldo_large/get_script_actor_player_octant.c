#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"


/* Return the direction from the reference position to the node position. */
s32 get_script_actor_player_octant(void) {
    ObjectPosition *node_pos = beldo_actor_node->position;
    s16 ref_x = view_reference_entity.x.w.i;
    s16 node_x = node_pos->x.w.i;

    if (ref_x < node_x) {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        if (ref_y < node_y)
            return 1;
        if (node_y < ref_y)
            return 7;
        return 0;
    } else if (node_x < ref_x) {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        if (ref_y < node_y)
            return 3;
        if (node_y < ref_y)
            return 5;
        return 4;
    } else {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        s32 direction = 6;
        if (ref_y < node_y)
            return 2;
        if (node_y < ref_y)
            return direction;
        return 0;
    }
}
