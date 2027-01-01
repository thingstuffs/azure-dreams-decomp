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
void cycle_slot_jackpot_palettes(MinigameImageAnimationObject *anim) {
    RECT rect;
    s16 phase;

    rect.w = JACKPOT_STRIP_WIDTH;
    rect.h = 1;

    switch (anim->state) {
    case JACKPOT_START:
        anim->timer = 120;
        anim->state++;
        break;
    case JACKPOT_CYCLE:
        break;
    default:
        return;
    }

    rect.y = 464;
    if ((anim->timer >> 1) & 1) {
        u32 *image = minigame_palette_backup_second_half_alias;

        rect.x = 64;
        LoadImage(&rect, image);
        rect.x = 80;
        LoadImage(&rect, image - 8);
    } else {
        u32 *image = minigame_palette_backup;

        rect.x = 64;
        LoadImage(&rect, image);
        rect.x = 80;
        LoadImage(&rect, image + 8);
    }

    rect.y = 504;
    phase = anim->timer % SLOT_STRIP_PHASE_COUNT;
    switch (phase) {
    case SLOT_STRIPS_LAST_FIRST:
        rect.x = 192;
        LoadImage(&rect, minigame_image_backup + 16);
        rect.x = 208;
        rect.w = JACKPOT_PAIR_COLORS;
        LoadImage(&rect, minigame_image_backup);
        break;
    case SLOT_STRIPS_FIRST_LAST:
        rect.x = 224;
        LoadImage(&rect, minigame_image_backup);
        rect.x = 192;
        rect.w = JACKPOT_PAIR_COLORS;
        LoadImage(&rect, minigame_image_backup + 8);
        break;
    case SLOT_STRIPS_ORIGINAL:
        rect.x = 192;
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
