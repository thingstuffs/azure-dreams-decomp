#include "common.h"
#include "town/minigame.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Animate image strips and signal completion when the timer expires. */
void old_slots_cycle_jackpot_palettes(MinigameImageAnimationObject *anim)
{
    RECT rect;
    s16 phase;
    u8 *image;
    s32 timer;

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
        image = town_hud_two_phase_strip_backup_second_half_alias;
        rect.x = 0x40;
        old_minigame_LoadImage(&rect, image);
        rect.x = 0x50;
        old_minigame_LoadImage(&rect, image - 0x20);
    } else {
        image = old_slots_two_phase_strip_backup;
        rect.x = 0x40;
        old_minigame_LoadImage(&rect, image);
        rect.x = 0x50;
        old_minigame_LoadImage(&rect, image + 0x20);
    }

    rect.y = 0x1F8;
    phase = anim->timer % SLOT_STRIP_PHASE_COUNT;
    switch (phase) {
    case SLOT_STRIPS_LAST_FIRST:
        image = town_hud_image_data_third_segment_alias;
        rect.x = 0xC0;
        old_minigame_LoadImage(&rect, image);
        rect.x = 0xD0;
        rect.w = JACKPOT_PAIR_COLORS;
        old_minigame_LoadImage(&rect, image - 0x40);
        break;
    case SLOT_STRIPS_FIRST_LAST:
        rect.x = 0xE0;
        old_minigame_LoadImage(&rect, old_slots_three_phase_strip_backup);
        image = old_slots_three_phase_strip_backup;
        rect.x = 0xC0;
        rect.w = JACKPOT_PAIR_COLORS;
        old_minigame_LoadImage(&rect, image + 0x20);
        break;
    case SLOT_STRIPS_ORIGINAL:
        rect.x = 0xC0;
        rect.w = JACKPOT_TRIO_COLORS;
        old_minigame_LoadImage(&rect, old_slots_three_phase_strip_backup);
        break;
    default:
        break;
    }

    timer = --anim->timer;
    if (timer <= 0) {
        u16 *flags = &NODE_HEADER(anim)->flags;

        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
