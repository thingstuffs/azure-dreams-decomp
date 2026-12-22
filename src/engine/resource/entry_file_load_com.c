/* Object removal flags, resource decode-buffer sizing and scene texture loading. */
#include "common.h"
#include "engine/node.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus/data.h"

/* Resource flag and load helpers. */

extern int D_800814A0;

/* Marks the node that holds this body for removal; a null body is ignored. */
void mark_object_removal_for_inner_release(void *body)
{
    unsigned short *flags;
    if (body != 0) {
        flags = &NODE_HEADER(body)->flags;
        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}

/*
 * Adds the amount to the global accumulator, the size of the ring buffer in use.
 */
void adjust_gpu_scratch_ring_size(int amount)
{
    gpu_scratch_ring_size = gpu_scratch_ring_size + amount;
}

extern PackedLoc scene_texture_data_resource[1];

/* Passes the global buffer to file_load_com. */
void load_scene_texture_resource(void)
{
    file_load_com(&scene_texture_data_resource);
}

extern int D_800814A0;

/* Marks the node that holds this body for removal; a null body is ignored. */
void flag_object_for_removal(void *body)
{
    unsigned short *flags;
    if (body != 0) {
        flags = &NODE_HEADER(body)->flags;
        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
