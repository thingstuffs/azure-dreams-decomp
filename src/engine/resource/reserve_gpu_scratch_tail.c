#include "common.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

/* The scratch write pointer, buffer base and ring size each occupy one word. */
/* Reserves bytes from the buffer's end, resetting its write pointer and waiting for the GPU on overlap. */
u8 *reserve_gpu_scratch_tail(s32 byte_count)
{
    u8 *reserved_start;
    s32 remaining_size;
    u8 *buffer_base;
    u8 *buffer_end;

    buffer_base = gpu_scratch_buffer_base;
    buffer_end = buffer_base + gpu_scratch_ring_size;
    if (gpu_scratch_write_pointer + byte_count >= buffer_end) {
        gpu_scratch_write_pointer = buffer_base;
        DrawSync(0);
    }
    {
        u8 *current_base = gpu_scratch_buffer_base;
        remaining_size = gpu_scratch_ring_size;
        reserved_start = current_base + remaining_size;
    }
    reserved_start = reserved_start - byte_count;
    gpu_scratch_ring_size = remaining_size - byte_count;
    return reserved_start;
}
