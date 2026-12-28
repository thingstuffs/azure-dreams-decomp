#include "shared/game_work.h"
#include "town/data.h"
#include "town/minigame/pool_palette_data.h"
#include "sdk/libgpu.h"

/* pool_clut_store: Store the pool CLUT and update its transfer region. */
void pool_clut_store(void)
{
    StoreImage(&pool_palette_rect_2, (u32 *)pool_palette_backup);
    DrawSync(0);
    MoveImage(&pool_palette_rect, 0x60, 0x1FA);
}
