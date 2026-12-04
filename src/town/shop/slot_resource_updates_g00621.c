/* Update slot countdowns, choices, and resource colors. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B6384, CL:town/func_800B63B8, CL:town/func_800B64A4. */
#include "town/shop/slot_resource_updates_g00621.h"
#include "town/shop.h"
#include "shared/item_menu.h"

/* Move three channel values a quarter of the way toward 0x80, snapping when within four. */
void move_color_channels_toward_neutral(SpriteColor *channels)
{
    s32 delta;
    s32 magnitude;
    s32 adjusted_delta;
    u8 value;

    if ((channels->word << 8) == 0x80808000) {
        return;
    }

    value = channels->c.r;
    delta = 0x80 - value;
    magnitude = (s16)delta;
    if (delta < 0) {
        magnitude = 0 - magnitude;
    }
    if (magnitude >= 5) {
        adjusted_delta = delta;
        if (adjusted_delta < 0) {
            adjusted_delta += 3;
        }
        channels->c.r = value + (adjusted_delta >> 2);
    } else {
        channels->c.r = 0x80;
    }

    value = channels->c.g;
    delta = 0x80 - value;
    magnitude = delta;
    magnitude = abs(magnitude);
    if (magnitude >= 5) {
        adjusted_delta = delta;
        if (adjusted_delta < 0) {
            adjusted_delta += 3;
        }
        channels->c.g = value + (adjusted_delta >> 2);
    } else {
        channels->c.g = 0x80;
    }

    value = channels->c.b;
    delta = 0x80 - value;
    magnitude = delta;
    magnitude = abs(magnitude);
    if (magnitude >= 5) {
        adjusted_delta = delta;
        channels->c.b = value + (adjusted_delta / 4);
    } else {
        channels->c.b = 0x80;
    }
}

/* Maps pressed buttons to choices 2, 3, or 4, marks the choice slot, and returns -1 when none is pressed. */
s32 select_choice_from_input_flags(s32 *choice_values)
{
    s32 choice;
    s32 town_flags;
    s32 selected_value;

    choice = -1;
    if (g_game_work.buttons != 0) {
        town_flags = (g_game_work.pressed_buttons);
        if (town_flags & 0x40) {
            choice = 2;
        } else if (town_flags & 0x10) {
            choice = 3;
        } else if (town_flags & 0x20) {
            choice = 4;
        }
    }
    selected_value = 4;
    if (choice != -1) {
        choice_values[choice + 3] = selected_value;
    }
    return choice;
}

/* Decrement countdowns for slots 2 through 4, processing resources whose countdown is zero. */
void fade_choice_slot_colors(void *state) {
    s32 countdown;
    ItemMenuPart *part;
    u32 slot_offset;
    s32 *table;
    s32 *entry;
    s32 slot;
    void *owner;
    void *count_cursor;

    owner = state;
    slot = 2;
    count_cursor = owner + 8;
    do {
        countdown = ((S_800B3C74_0 *)count_cursor)->unk_0C;
        slot_offset = slot << 2;
        if (countdown == 0) {
            table = ((S_800B3C74_1 *)owner)->unk_5C;
            entry = (s32 *)(slot_offset + (unsigned long)table);
            part = (ItemMenuPart *)(unsigned long)*entry;
            count_cursor += 4;
            move_color_channels_toward_neutral(&part->position->color);
        } else {
            countdown--;
            ((S_800B3C74_0 *)count_cursor)->unk_0C = countdown;
            count_cursor += 4;
        }
        slot += 1;
    } while (slot < 5);
}
