#include "dungeon/effect/shade.h"
#include "common.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "engine/node.h"
typedef struct ParticleOrigin ParticleOrigin;
#include "engine/node/allocation.h"
#include "dungeon/effect.h"
#include "dungeon/effect/travel_callbacks_api.h"
#include "dungeon/spell/demirror.h"
#include "dungeon/effect/shade/row_quad_colors.h"

/* Creates an object at the origin under the owner and a ring of 16 trails running out from it. Returns the object, or
 * NULL. */
ObjectNodeHeader *create_fading_particle_ring(void *owner_body, ObjectPosition *origin, s32 unused,
                                              ActorRecord *target) {
    ObjectNodeHeader *owner;
    s32 step;
    ObjectPosition *ring_position;
    ObjectNodeHeader *object;
    RadialColorEffectBody *body;

    owner = NODE_HEADER(owner_body);
    object = alloc_list_node(NODE_SPRITE, &owner->next);
    if (object != NULL) {
        object->update_callback = expire_particle_ring_after_delay;
        register_node(object, draw_adjacent_row_quads);

        ring_position = object->position;
        ring_position->x.w.i = origin->x.w.i;
        step = 0;
        ring_position->y.w.i = origin->y.w.i;
        ring_position->z.w.i = origin->z.w.i;
        body = NODE_BODY(object);
        body->target = target;

        do {
            create_radial_shaded_line_segment(ring_position, step << 8, 64, -256, &NODE_HEADER(owner_body)->next);
            step += 1;
        } while (step < PARTICLE_GRID_COLUMNS);
    }
    return object;
}
