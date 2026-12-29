#include "dungeon/effect/shade.h"
#include "common.h"
#include "shared/entity.h"

#include "shared/object_node.h"
#include "engine/node.h"
typedef struct ParticleOrigin ParticleOrigin;
#include "engine/node/allocation.h"
#include "dungeon/effect.h"
#include "dungeon/effect/travel_callbacks_api.h"
#include "dungeon/effect/sprite/create_radial_effect_from_source.h"
#include "dungeon/effect/shade/row_quad_colors.h"



/* Creates an object at the origin under the owner and a ring of 16 trails running out from it. Returns the object, or
 * NULL. */
void *create_fading_particle_ring(void *owner_body, ObjectPosition *origin, s32 unused, ActorRecord *target)
{
    ObjectNodeHeader *owner;
    s32 step;
    ObjectPosition *child;
    ObjectNodeHeader *object;
    RadialColorEffectBody *body;

    owner = NODE_HEADER(owner_body);
    object = allocate_list_node(NODE_SPRITE, &owner->next);
    if (object != 0) {
        object->update_callback = expire_particle_ring_after_delay;
        register_node(object, draw_adjacent_row_quads);

        child = object->position;
        child->x.w.i = origin->x.w.i;
        step = 0;
        child->y.w.i = origin->y.w.i;
        child->z.w.i = origin->z.w.i;
        body = NODE_BODY(object);
        body->target = target;

        do {
            create_radial_shaded_line_segment(child, step << 8, 0x40, -0x100, &NODE_HEADER(owner_body)->next);
            step += 1;
        } while (step < PARTICLE_GRID_COLUMNS);
    }
    return object;
}
