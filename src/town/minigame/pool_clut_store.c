#include "shared/game_work.h"
#include "town/data.h"
#include "town/minigame/pool_palette_data.h"
#include "sdk/libgpu.h"

/* Back up the second pool palette, wait for the transfer, then copy the first to VRAM (96, 506). */
void pool_clut_store(void)
{
    StoreImage(&pool_palette_rect_2, (u32 *)pool_palette_backup);
    DrawSync(GPU_SYNC_WAIT);
    MoveImage(&pool_palette_rect, 0x60, 0x1FA);
}
