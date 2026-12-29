#include "script_symbols.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "engine/runtime.h"

#include "engine/node/allocation.h"

/* Clears F_selfy_magic_trg and creates an object that spawns a burst of particles around the origin. Always returns
 * 0. */
#include "town/map/object.h"
#include "script_symbols.h"

s32 create_burst_particle_spawner(struct ObjectPosition *origin)
{
    ObjectNodeHeader *object;
    void (*update_callback)();
    ObjectNodeHeader **list_head;
    clear_resident_bit(F_selfy_magic_trg);
    list_head = &scene_object_list_anchor.next;
    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, list_head);
    if (object != 0) {
        update_callback = spawn_burst_particles_around_origin;
        object->update_callback = update_callback;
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
