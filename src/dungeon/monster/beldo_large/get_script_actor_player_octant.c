#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/direction.h"

/* Return the direction from the reference position to the node position. */
s32 get_player_to_beldo_direction_by_sign(void) {
    ObjectPosition *node_pos = beldo_actor_node->position;
    s16 ref_x = view_reference_entity.x.w.i;
    s16 node_x = node_pos->x.w.i;

    if (ref_x < node_x) {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        if (ref_y < node_y)
            return MAP_DIR_POS_X_POS_Y;
        if (node_y < ref_y)
            return MAP_DIR_POS_X_NEG_Y;
        return MAP_DIR_POS_X;
    } else if (node_x < ref_x) {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        if (ref_y < node_y)
            return MAP_DIR_NEG_X_POS_Y;
        if (node_y < ref_y)
            return MAP_DIR_NEG_X_NEG_Y;
        return MAP_DIR_NEG_X;
    } else {
        s16 ref_y = view_reference_entity.y.w.i;
        s16 node_y = node_pos->y.w.i;
        s32 direction = MAP_DIR_NEG_Y;
        if (ref_y < node_y)
            return MAP_DIR_POS_Y;
        if (node_y < ref_y)
            return direction;
        return 0;
    }
}
