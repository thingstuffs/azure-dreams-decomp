#include "engine/graphics/texture_decode.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

/* Decode into the second half of the reservation and expand into the first. */
void decode_compressed_image_to_vram(void *src, RECT *rect) {
    s32 vram_word_count;
    s32 image_bytes;

    vram_word_count = rect->w * rect->h;
    image_bytes = vram_word_count * 2;
    if (gpu_scratch_buffer_base + gpu_scratch_ring_size <= gpu_scratch_write_pointer + vram_word_count * 4 + 2) {
        gpu_scratch_write_pointer = gpu_scratch_buffer_base;
        DrawSync(GPU_SYNC_WAIT);
    }
    decompress_lz(src, gpu_scratch_write_pointer + image_bytes);
    expand_six_bit_runs(gpu_scratch_write_pointer + image_bytes, gpu_scratch_write_pointer);
    LoadImage(rect, gpu_scratch_write_pointer);
    gpu_scratch_write_pointer += image_bytes;
}
