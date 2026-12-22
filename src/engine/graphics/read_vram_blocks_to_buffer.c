#include "common.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

#include "slus/gpu_scratch_data.h"

/*
 * Reads two adjacent VRAM blocks and decodes their data into a buffer at 0x80016000.
 */
void read_vram_blocks_to_buffer(void)
{
    RECT rect;
    void *decode_dst;
    s16 rect_x;
    s16 rect_w;
    s16 rect_h;
    s16 rect_y;
    s32 block_index;

    decode_dst = (void *)0x80016000;
    DrawSync(0);

    block_index = 0;
    rect_x = 0x140;
    rect_w = 0x40;
    rect_h = 0x80;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    rect_y = 0x100;

    for (; block_index < 2; block_index++) {
        rect.y = rect_y;
        rect.x = rect_x;
        rect.w = rect_w;
        rect.h = rect_h;
        StoreImage(&rect, gpu_scratch_buffer_base);
        rect_y += 0x80;
        DrawSync(0);
        decode_dst = decompress_lz(gpu_scratch_write_pointer, decode_dst);
    }
}
