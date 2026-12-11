#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "slus/gp_af3_pair.h"

/* One image of a dispatch entry's images list (DispatchEntryHandlers.images; a null data pointer ends it):
 * compressed pixel data and the VRAM rectangle it is loaded into. */
typedef struct DispatchImage {
    void *data;
    RECT rect;
    s32 unk0C;
} DispatchImage;

/* Uploads a null-terminated image list to VRAM through a staging buffer. */
void decode_and_upload_image_array(DispatchImage *images)
{
    DispatchImage *entry;
    s32 width;
    s32 column_bytes;
    s32 image_bytes;

    entry = images;
    while (entry->data != 0) {
        width = entry->rect.w;
        column_bytes = entry->rect.h * 2;
        image_bytes = width * column_bytes;
        if ((u32)(gpu_scratch_buffer_base + gpu_scratch_ring_size) >=
            (u32)(gpu_scratch_write_pointer + image_bytes)) {
            gpu_scratch_write_pointer = gpu_scratch_buffer_base;
            DrawSync(0);
        }
        decompress_lz(entry->data, (void *)gpu_scratch_write_pointer);
        LoadImage(&entry->rect, (void *)gpu_scratch_write_pointer);
        width = entry->rect.w;
        column_bytes = entry->rect.h * 2;
        image_bytes = width * column_bytes;
        entry++;
        gpu_scratch_write_pointer += image_bytes;
    }
}
