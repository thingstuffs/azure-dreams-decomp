#include "common.h"
#include "engine/graphics.h"
#include "shared/town_scene_image.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

#include "slus/gpu_scratch_data.h"

/*
 * Reads two adjacent VRAM blocks and decodes the dungeon menu they hold to its load address.
 */
void decompress_image_from_vram_blocks(void) {
    RECT rect;
    void *decode_dst = LOADED_IMAGE_BASE;
    s32 i;

    DrawSync(GPU_SYNC_WAIT);
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;

    for (i = 0; i < 2; i++) {
        rect.x = 320;
        rect.y = 256 + i * 128;
        rect.w = 64;
        rect.h = 128;
        StoreImage(&rect, gpu_scratch_buffer_base);
        DrawSync(GPU_SYNC_WAIT);
        decode_dst = decompress_lz(gpu_scratch_write_pointer, decode_dst);
    }
}
