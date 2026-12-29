/* Update slot countdowns, choices, and resource colors. */
#include "town/shop/slot_resource_updates_g00621.h"
#include "town/shop.h"
#include "shared/pad_state.h"
#include "shared/item_menu.h"

/* Move three channel values a quarter of the way toward 0x80, snapping when within four. */
void move_color_channels_toward_neutral(SpriteColor *channels)
{
    s32 delta;
    s32 magnitude;
    s32 adjusted_delta;
    u8 channel_level;

    if ((channels->word << 8) == (COLOR_NEUTRAL << 8)) {
        return;
    }

    channel_level = channels->c.r;
    delta = COLOR_NEUTRAL_LEVEL - channel_level;
    magnitude = (s16)delta;
    if (delta < 0) {
        magnitude = 0 - magnitude;
    }
    if (magnitude >= 5) {
        adjusted_delta = delta;
        if (adjusted_delta < 0) {
            adjusted_delta += 3;
        }
        channels->c.r = channel_level + (adjusted_delta >> 2);
    } else {
        channels->c.r = COLOR_NEUTRAL_LEVEL;
    }

    channel_level = channels->c.g;
    delta = COLOR_NEUTRAL_LEVEL - channel_level;
    magnitude = delta;
    magnitude = abs(magnitude);
    if (magnitude >= 5) {
        adjusted_delta = delta;
        if (adjusted_delta < 0) {
            adjusted_delta += 3;
        }
        channels->c.g = channel_level + (adjusted_delta >> 2);
    } else {
        channels->c.g = COLOR_NEUTRAL_LEVEL;
    }

    channel_level = channels->c.b;
    delta = COLOR_NEUTRAL_LEVEL - channel_level;
    magnitude = delta;
    magnitude = abs(magnitude);
    if (magnitude >= 5) {
        adjusted_delta = delta;
        channels->c.b = channel_level + (adjusted_delta / 4);
    } else {
        channels->c.b = COLOR_NEUTRAL_LEVEL;
    }
}

/* Maps pressed buttons to choices 2, 3, or 4, marks the choice slot, and returns -1 when none is pressed. */
s32 select_choice_from_input_flags(StorageMenuObject *menu)
{
    s32 choice;
    s32 pressed_buttons;
    s32 choice_ticks;

    choice = STORAGE_CHOICE_NONE;
    if (g_game_work.controller.held != 0) {
        pressed_buttons = g_game_work.controller.pressed;
        if (pressed_buttons & PAD_CROSS) {
            choice = STORAGE_CHOICE_CROSS;
        } else if (pressed_buttons & PAD_TRIANGLE) {
            choice = STORAGE_CHOICE_TRIANGLE;
        } else if (pressed_buttons & PAD_CIRCLE) {
            choice = STORAGE_CHOICE_CIRCLE;
        }
    }
    choice_ticks = 4;
    if (choice != STORAGE_CHOICE_NONE) {
        *(menu->choice_ticks + (choice - STORAGE_CHOICE_CROSS)) = choice_ticks;
    }
    return choice;
}

/* Decrement countdowns for slots 2 through 4, processing resources whose countdown is zero. */
void fade_choice_slot_colors(StorageMenuObject *menu) {
    s32 slot;

    for (slot = STORAGE_CHOICE_CROSS; slot < STORAGE_CHOICE_END; slot++) {
        if (menu->choice_ticks[slot - STORAGE_CHOICE_CROSS] == 0) {
            move_color_channels_toward_neutral(&menu->parts[slot]->position->color);
        } else {
            menu->choice_ticks[slot - STORAGE_CHOICE_CROSS]--;
        }
    }
}
