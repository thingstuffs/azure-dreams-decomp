#include "common.h"
#include "shared/object_node.h"
#include "engine/window.h"
#include "engine/node.h"
#include "town/map/position.h"
#include "town/map/state.h"
#include "town/map.h"

/* Set up a ring effect object: its update and draw callbacks, sprite scale, random color phases and four map squares
 * around it. */
void init_shaded_ring_prop_and_map_tiles(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = run_prop_callback_or_retire;
    object->state_callback = update_ring_color_phases;
    sprite->scale_x = 0x37;
    sprite->scale_y = 0x37;
    sprite->offset_x = -256;
    position->velocity_x.w.i = scale_random_by_limit(0xFFFF);
    position->velocity_y.w.i = scale_random_by_limit(0xFFFF);
    position->velocity_z.w.i = scale_random_by_limit(0xFFFF);
    register_node_if_unregistered(object, draw_linked_shaded_quad_rings);
    write_map_mod_square(0x10, 0x11, 0x12, 0x13, position);
}
