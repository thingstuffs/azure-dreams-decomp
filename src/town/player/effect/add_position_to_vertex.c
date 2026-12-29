#include "common.h"
#include "shared/entity.h"
#include "sdk/libgte_matrix.h"

/* Add three record increments to the corresponding 16-bit components. */
#include "town/event/mesh_quad_transform_g00591.h"

void add_position_to_vertex(SVECTOR *components, Fixed1616 increments[3]) {
    components->vx += increments[0].w.i;
    components->vy += increments[1].w.i;
    components->vz += increments[2].w.i;
}
