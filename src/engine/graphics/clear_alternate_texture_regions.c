#include "common.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"

#include "engine/graphics/texture_clear.h"

/* Uploads a zeroed buffer to the selected rectangle, submits two transfers, and waits for drawing. */
void clear_alternate_texture_regions(s16 use_alt_rect) {
    void *clear_buf;

    clear_buf = alloc_gpu_scratch_ring(0x2000);
    bzero(clear_buf, 0x2000);

    if (use_alt_rect) {
        LoadImage(&alternate_texture_clear_rect_1.area, clear_buf);
        upload_vram_row_and_cache(clear_buf, CLUT_ID(0, 489), 1, PALETTES_NOT_KEPT);
        upload_vram_row_and_cache(clear_buf, CLUT_ID(0, 487), 1, PALETTES_NOT_KEPT);
    } else {
        LoadImage(&alternate_texture_clear_rect_0.area, clear_buf);
        upload_vram_row_and_cache(clear_buf, CLUT_ID(16, 489), 1, PALETTES_NOT_KEPT);
        upload_vram_row_and_cache(clear_buf, CLUT_ID(16, 487), 1, PALETTES_NOT_KEPT);
    }
    DrawSync(GPU_SYNC_WAIT);
}
