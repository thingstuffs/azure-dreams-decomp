#include "dungeon/effect/shade.h"
#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"

#include "shared/object_node.h"
#include "engine/node.h"
typedef struct ParticleOrigin ParticleOrigin;
#include "engine/node/allocation.h"
#include "dungeon/effect.h"
#include "dungeon/effect/travel_callbacks_api.h"



/* Creates an object, copies three source fields to its child, and applies sixteen setup steps. */
void *create_fading_particle_ring(void *owner_body, void *source, s32 unused, s32 object_value)
{
    register u32 stored_value;
    ObjectNodeHeader *owner;
    s32 step;
    ObjectPosition *child;
    ObjectNodeHeader *object;

    stored_value = object_value;
    owner = NODE_HEADER(owner_body);
    object = allocate_list_node(2, &owner->next);
    if (object != 0) {
        object->update_callback = advance_object_and_global_counters;
        register_node(object, draw_adjacent_row_quads);

        child = object->position;
        child->x.w.i = *(u16 *)((u8 *)source + 2);
        step = 0;
        child->y.w.i = *(u16 *)((u8 *)source + 6);
        child->z.w.i = *(u16 *)((u8 *)source + 0xA);
        source = owner;
        *(s32 *)(NODE_BODY(object)) = stored_value;

        do {
            create_moving_fading_particle(child, (s16)(step << 8), 0x40, -0x100, source);
            step += 1;
        } while (step < 0x10);
    }
    return object;
}
