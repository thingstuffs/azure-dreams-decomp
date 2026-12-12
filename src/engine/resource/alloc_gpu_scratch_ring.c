#include "common.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "engine/graphics/image_scratch.h"
#include "slus/data.h"

/* Allocates ring buffer space, wrapping and syncing the GPU when the request reaches the buffer end. */
void *alloc_gpu_scratch_ring(s32 size)
{
    u8 *buffer_base = gpu_scratch_buffer_base;

    if (buffer_base + gpu_scratch_ring_size <= gpu_scratch_write_pointer + size) {
        gpu_scratch_write_pointer = buffer_base;
        DrawSync(0);
    }
    {
        u8 *allocation = gpu_scratch_write_pointer;
        gpu_scratch_write_pointer = gpu_scratch_write_pointer + size;
        return allocation;
    }
}
