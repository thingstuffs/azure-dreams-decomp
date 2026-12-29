#include "town/minigame/object_setup.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "town/minigame.h"
#include "town/data.h"
#include "shared/object_node.h"





/* Cycle the slot jackpot palettes in VRAM for 120 ticks and then mark the animation for removal. */
void cycle_slot_jackpot_palettes(MinigameImageAnimationObject *anim)
{
    RECT rect;
    s16 phase;

    rect.w = 0x10;
    rect.h = 1;

    switch (anim->state) {
    case JACKPOT_START:
        anim->timer = 0x78;
        anim->state++;
        break;
    case JACKPOT_CYCLE:
        break;
    default:
        return;
    }

    rect.y = 0x1D0;
    if ((anim->timer >> 1) & 1) {
        u32 *image = minigame_palette_backup_second_half_alias;

        rect.x = 0x40;
        LoadImage(&rect, image);
        rect.x = 0x50;
        LoadImage(&rect, image - 8);
    } else {
        u32 *image = minigame_palette_backup;

        rect.x = 0x40;
        LoadImage(&rect, image);
        rect.x = 0x50;
        LoadImage(&rect, image + 8);
    }

    rect.y = 0x1F8;
    phase = anim->timer % SLOT_STRIP_PHASE_COUNT;
    switch (phase) {
    case SLOT_STRIPS_LAST_FIRST:
    {
        rect.x = 0xC0;
        LoadImage(&rect, minigame_image_backup + 16);
        rect.x = 0xD0;
        rect.w = JACKPOT_PAIR_COLORS;
        LoadImage(&rect, minigame_image_backup);
        break;
    }
    case SLOT_STRIPS_FIRST_LAST:
    {
        rect.x = 0xE0;
        LoadImage(&rect, minigame_image_backup);
        rect.x = 0xC0;
        rect.w = JACKPOT_PAIR_COLORS;
        LoadImage(&rect, minigame_image_backup + 8);
        break;
    }
    case SLOT_STRIPS_ORIGINAL:
        rect.x = 0xC0;
        rect.w = JACKPOT_TRIO_COLORS;
        LoadImage(&rect, minigame_image_backup);
        break;
    default:
        break;
    }

    anim->timer--;
    if (anim->timer <= 0) {
        NODE_MARK_REMOVE(anim);
    }
}
