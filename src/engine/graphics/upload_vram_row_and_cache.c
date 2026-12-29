#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/data.h"

#include "sdk/libgpu_types.h"
#include "slus.h"

enum { VRAM_CACHE_ROW_MASK = 0x3F };
enum { VRAM_CACHE_ADDRESS_MASK = 0xFFFFFF };
enum { VRAM_CACHE_COUNT_SHIFT = 24 };

/* Clears all 128 vram_row_upload_cache words from the last entry to the first. */
void clear_vram_row_upload_cache(void) {
    s32 index;

    for (index = 0x7F; index >= 0; index--) {
        vram_row_upload_cache[index] = 0;
    }
}

/* The palette cache splits its slot indexes into two banks of rows. */
enum PaletteCacheLayout {
    PALETTE_CACHE_SPILL_LIMIT = 0x10, /* Invalidate the other bank when an upload exceeds this many blocks */
    PALETTE_CACHE_BANK_BIT = 0x40, /* Select the second cache bank and offset its uploads horizontally */
    PALETTE_CACHE_BANK_SLOTS = 0x40, /* Locate the corresponding entry in the second bank */
};

/* Uploads a palette row of block_count * 16 colors and keeps its source and block count in the cache; flags skip
 * either. */
void upload_vram_row_and_cache(void *colors, s32 clut_id, s32 block_count, s32 skip_flags)
{
    s32 flags = skip_flags;
    s32 slot = (clut_id - 0x7000) >> CLUT_Y_SHIFT;

    if (!(flags & PALETTES_NOT_SENT)) {
        RECT rect;
        rect.x = ((slot & PALETTE_CACHE_BANK_BIT) << 1) + ((clut_id & CLUT_COLUMN_MASK) << 4);
        rect.y = (slot & VRAM_CACHE_ROW_MASK) + 0x1C0;
        rect.w = block_count << PALETTE_BLOCK_SHIFT;
        rect.h = 1;
        LoadImage(&rect, colors);
    }
    if (!(flags & PALETTES_NOT_KEPT)) {
        vram_row_upload_cache[slot] = ((u32)colors & VRAM_CACHE_ADDRESS_MASK) | (block_count << VRAM_CACHE_COUNT_SHIFT);
    }
    if (slot < PALETTE_CACHE_BANK_SLOTS && block_count > PALETTE_CACHE_SPILL_LIMIT) {
        s32 *cache = vram_row_upload_cache;

        cache[slot + PALETTE_CACHE_BANK_SLOTS] = 0;
    }
}
