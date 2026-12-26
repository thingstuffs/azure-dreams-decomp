#include "script_symbols.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "engine/runtime.h"

#include "engine/node/allocation.h"

/* Creates an object and initializes its data pointer and three input values. */
#include "town/map/object.h"
#include "script_symbols.h"

s32 create_burst_particle_spawner(struct ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    void (*object_data)();
    ObjectNodeHeader **init_data;
    clear_resident_bit(F_selfy_magic_trg);
    init_data = &scene_object_list_anchor.next;
    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, init_data);
    if (object != 0) {
        object_data = spawn_burst_particles_around_origin;
        object->update_callback = object_data;
        object->position->x.v = origin->x.v;
        object->position->y.v = origin->y.v;
        object->position->z.v = origin->z.v;
    }
    if (object) {
        return 0;
    }
    else {
        return 0;
    }
}
