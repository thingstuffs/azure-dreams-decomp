#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"

#include "sdk/libgpu_types.h"

/* Uploads a VRAM strip and records its source and width in the cache. */
void upload_vram_row_and_cache(void *colors, s32 vram_addr, s32 block_count, s32 skip_flags)
{
    s32 flags = skip_flags;
    s32 slot = (vram_addr - 0x7000) >> 6;

    if (!(flags & 1)) {
        RECT rect;
        rect.x = ((slot & 0x40) << 1) + ((vram_addr & 0x3F) << 4);
        rect.y = (slot & 0x3F) + 0x1C0;
        rect.w = block_count << 4;
        rect.h = 1;
        LoadImage(&rect, colors);
    }
    if (!(flags & 2)) {
        vram_row_upload_cache[slot] = ((u32)colors & 0xFFFFFF) | (block_count << 24);
    }
    if (slot < 0x40 && block_count > 0x10) {
        s32 *cache = vram_row_upload_cache;

        cache[slot + 0x40] = 0;
    }
}
