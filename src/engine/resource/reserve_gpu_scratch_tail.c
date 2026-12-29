#include "common.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

/* Takes byte_count from the end of the GPU scratch ring; if writing has reached that part, waits for drawing and
 * restarts at the base. */
u8 *reserve_gpu_scratch_tail(s32 byte_count)
{
    u8 *current_base;
    u8 *reserved_start;
    s32 remaining_size;
    void *buffer_base;
    void *buffer_end;

    buffer_base = gpu_scratch_buffer_base;
    buffer_end = buffer_base + gpu_scratch_ring_size;
    if (gpu_scratch_write_pointer + byte_count >= buffer_end) {
        gpu_scratch_write_pointer = buffer_base;
        DrawSync(GPU_SYNC_WAIT);
    }
    current_base = gpu_scratch_buffer_base;
    remaining_size = gpu_scratch_ring_size;
    reserved_start = current_base + remaining_size;
    reserved_start -= byte_count;
    gpu_scratch_ring_size = remaining_size - byte_count;
    return reserved_start;
}
