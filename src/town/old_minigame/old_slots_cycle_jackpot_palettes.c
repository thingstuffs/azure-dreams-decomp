#include "common.h"
#include "town/minigame.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Animate image strips and signal completion when the timer expires. */
void old_slots_cycle_jackpot_palettes(MinigameImageAnimationObject *callback)
{
    RECT rect;
    s16 phase;
    u8 *image;
    s32 timer;

    rect.w = 0x10;
    rect.h = 1;

    switch (callback->state) {
    case 0:
        callback->timer = 0x78;
        callback->state++;
        break;
    case 1:
        break;
    default:
        return;
    }

    rect.y = 0x1D0;
    if ((callback->timer >> 1) & 1) {
        image = town_hud_two_phase_strip_backup_second_half_alias;
        rect.x = 0x40;
        LoadImage_8006E854(&rect, image);
        rect.x = 0x50;
        LoadImage_8006E854(&rect, image - 0x20);
    } else {
        image = old_slots_two_phase_strip_backup;
        rect.x = 0x40;
        LoadImage_8006E854(&rect, image);
        rect.x = 0x50;
        LoadImage_8006E854(&rect, image + 0x20);
    }

    rect.y = 0x1F8;
    phase = callback->timer % 3;
    switch (phase) {
    case 0:
        image = town_hud_image_data_third_segment_alias;
        rect.x = 0xC0;
        LoadImage_8006E854(&rect, image);
        rect.x = 0xD0;
        rect.w = 0x20;
        LoadImage_8006E854(&rect, image - 0x40);
        break;
    case 1:
        rect.x = 0xE0;
        LoadImage_8006E854(&rect, old_slots_three_phase_strip_backup);
        image = old_slots_three_phase_strip_backup;
        rect.x = 0xC0;
        rect.w = 0x20;
        LoadImage_8006E854(&rect, image + 0x20);
        break;
    case 2:
        rect.x = 0xC0;
        rect.w = 0x30;
        LoadImage_8006E854(&rect, old_slots_three_phase_strip_backup);
        break;
    default:
        break;
    }

    timer = --callback->timer;
    if (timer <= 0) {
        u16 *flags = &NODE_HEADER(callback)->flags;

        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
