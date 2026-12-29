#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/libcard/message.h"
#include "sdk/libgpu.h"


/* Puts the chosen icon's palette into the save and reads that icon's three frames from VRAM into CARD_SAVE_IMAGE. */
void card_boot_store_save_icon_clut_and_frames(CardSaveImage *save, s32 record_index)
{
    RECT descriptor;
    u32 *entry;
    s32 entry_index;

    descriptor = card_boot_save_icon_frame_rect;
    save->icon_clut = card_boot_save_icon_palettes[record_index];
    entry_index = 0;
    entry = CARD_SAVE_IMAGE->icon_frames[0];
    descriptor.y += record_index * 0x10;
    do {
        StoreImage(&descriptor, entry);
        descriptor.x += 4;
        entry += 0x20;
    } while (++entry_index < 3);
    DrawSync(GPU_SYNC_WAIT);
}
