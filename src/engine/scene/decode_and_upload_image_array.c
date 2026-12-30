#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"
#include "engine/scene/dispatch_image.h"

/* Uploads a null-terminated image list to VRAM through a staging buffer. */
void decode_and_upload_image_array(DispatchImage *images) {
    DispatchImage *entry;
    s32 width;
    s32 column_bytes;
    s32 image_bytes;

    entry = images;
    while (entry->compressed_pixels != NULL) {
        width = entry->rect.w;
        column_bytes = entry->rect.h * 2;
        image_bytes = width * column_bytes;
        if (gpu_scratch_buffer_base + gpu_scratch_ring_size >= gpu_scratch_write_pointer + image_bytes) {
            gpu_scratch_write_pointer = gpu_scratch_buffer_base;
            DrawSync(GPU_SYNC_WAIT);
        }
        decompress_lz(entry->compressed_pixels, gpu_scratch_write_pointer);
        LoadImage(&entry->rect, gpu_scratch_write_pointer);
        width = entry->rect.w;
        column_bytes = entry->rect.h * 2;
        image_bytes = width * column_bytes;
        entry++;
        gpu_scratch_write_pointer += image_bytes;
    }
}
