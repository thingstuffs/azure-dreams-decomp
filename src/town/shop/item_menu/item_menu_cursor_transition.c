/* Item menu cursor transition. */
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop.h"

/* Reset the horizontal positions of each row's panel, left and middle graphics and text, and restore the panel's
 * base color. */
void style_item_menu_entry_records(ItemMenuTransition *collection) {
    s32 entry_index;

    entry_index = 0;
    if (collection->motion.entry_count > 0) {
        do {
            collection->parts[ITEM_ROW_PANEL + entry_index]->position->x = 32;
            collection->parts[ITEM_ROW_PANEL + entry_index]->position->color.c.r = MENU_ROW_IDLE_RED_GREEN;
            collection->parts[ITEM_ROW_PANEL + entry_index]->position->color.c.g = MENU_ROW_IDLE_RED_GREEN;
            collection->parts[ITEM_ROW_PANEL + entry_index]->position->color.c.b = MENU_ROW_IDLE_BLUE;
            collection->parts[ITEM_ROW_LEFT + entry_index]->position->x = 9;
            collection->parts[ITEM_ROW_MIDDLE + entry_index]->position->x = 57;
            collection->parts[ITEM_ROW_TEXT + entry_index]->position->x = 143;
            entry_index += 1;
        } while (entry_index < collection->motion.entry_count);
    }
}

/* Animate the cursor position, row offsets, and colors during a row transition. */
void animate_item_menu_cursor_transition(ItemMenuTransition *transition) {
    s32 start_row;
    s32 start_r_duration;
    s32 start_g_duration;
    s32 end_r_duration;
    s32 end_g_duration;
    s32 slide_offset;
    s32 cursor_offset;
    s32 start_b_duration;
    s32 row_delta;
    s32 scaled_progress;
    s32 end_b_duration;
    ItemMenuPartPosition *cursor_position;

    style_item_menu_entry_records(transition);
    start_row = transition->motion.previous_row;
    row_delta = transition->motion.selected_row - start_row;
    scaled_progress = transition->motion.row_transition_progress * 0x10;
    cursor_offset = row_delta * scaled_progress / transition->motion.row_transition_duration + 0xA;
    cursor_position = transition->parts[ITEM_ROW_CURSOR]->position;
    cursor_position->y = start_row * 16 + cursor_offset;
    slide_offset = (transition->motion.row_transition_progress * 8) / transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.previous_row]->position->x =
        (40 - slide_offset);
    transition->parts[ITEM_ROW_PANEL + transition->motion.selected_row]->position->x =
        (slide_offset + 32);
    transition->parts[ITEM_ROW_TEXT + transition->motion.previous_row]->position->x =
        (151 - slide_offset);
    transition->parts[ITEM_ROW_TEXT + transition->motion.selected_row]->position->x =
        (slide_offset + 143);
    transition->parts[ITEM_ROW_LEFT + transition->motion.previous_row]->position->x =
        (17 - slide_offset);
    transition->parts[ITEM_ROW_LEFT + transition->motion.selected_row]->position->x = slide_offset + 9;
    transition->parts[ITEM_ROW_MIDDLE + transition->motion.previous_row]->position->x =
        (65 - slide_offset);
    transition->parts[ITEM_ROW_MIDDLE + transition->motion.selected_row]->position->x =
        (slide_offset + 57);
    start_r_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.previous_row]->position->color.c.r =
        (((start_r_duration - transition->motion.row_transition_progress) * 0x18) / start_r_duration +
         MENU_ROW_IDLE_RED_GREEN);
    start_g_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.previous_row]->position->color.c.g =
        (((start_g_duration - transition->motion.row_transition_progress) * 0x18) / start_g_duration +
         MENU_ROW_IDLE_RED_GREEN);
    start_b_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.previous_row]->position->color.c.b =
        (((start_b_duration - transition->motion.row_transition_progress) << 5) / start_b_duration +
         MENU_ROW_IDLE_BLUE);
    end_r_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.selected_row]->position->color.c.r =
        (COLOR_NEUTRAL_LEVEL - ((end_r_duration - transition->motion.row_transition_progress) * 0x18) / end_r_duration);
    end_g_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.selected_row]->position->color.c.g =
        (COLOR_NEUTRAL_LEVEL - ((end_g_duration - transition->motion.row_transition_progress) * 0x18) / end_g_duration);
    end_b_duration = transition->motion.row_transition_duration;
    transition->parts[ITEM_ROW_PANEL + transition->motion.selected_row]->position->color.c.b =
        (COLOR_NEUTRAL_LEVEL - ((end_b_duration - transition->motion.row_transition_progress) << 5) / end_b_duration);
}
