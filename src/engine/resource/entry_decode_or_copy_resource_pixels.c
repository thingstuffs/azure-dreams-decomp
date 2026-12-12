#include "engine/graphics/texture_decode.h"
#include "common.h"
#include "engine/resource.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

/* Decodes and uploads an image, wrapping the decode buffer and waiting for the GPU when full. */
void decode_upload_image_from_wrapping_buffer(void *encoded_data, RECT *image_rect)
{
    s32 height_bytes;
    s32 image_bytes;

    height_bytes = image_rect->h * 2;
    image_bytes = image_rect->w * height_bytes;
    if (gpu_scratch_buffer_base + gpu_scratch_ring_size <= gpu_scratch_write_pointer + image_bytes) {
        gpu_scratch_write_pointer = gpu_scratch_buffer_base;
        DrawSync(0);
    }
    decode_or_copy_resource_pixels(encoded_data, gpu_scratch_write_pointer);
    LoadImage(image_rect, (u32 *)gpu_scratch_write_pointer);
    height_bytes = image_rect->h * 2;
    image_bytes = image_rect->w * height_bytes;
    gpu_scratch_write_pointer = gpu_scratch_write_pointer + image_bytes;
}
