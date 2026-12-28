#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "shared/pad_state.h"
#include "frontend/card/server_aliases.h"


extern s32 boot_pressed_buttons;

/* Handles menu selection, held-button repeats, and menu exit. */
void handle_menu_selection_input(CardDevLoadSlotScreen *screen)
{
    s32 held_buttons;
    s32 pressed_buttons;
    s32 direction;
    s32 repeat_ticks;
    s32 repeat_buttons;
    s32 *buttons;

    buttons = &boot_pad_state.held;
    held_buttons = buttons[0];
    direction = 0;
    if (held_buttons != 0) {
        buttons = &boot_pressed_buttons;
        pressed_buttons = buttons[0];
        if (pressed_buttons & PAD_CROSS) {
            SD_Call_80063FF8(0x515);
            card_dev_release_save_destination_parts(NODE_HEADER(screen));
            create_card_dev_chooser(screen->request, screen->mode);
            return;
        }
        if (pressed_buttons & PAD_CIRCLE) {
            SD_Call_80063FF8(0x514);
            route_save_destination_choice(screen);
        } else if (held_buttons & (PAD_UP | PAD_DOWN)) {
            if (pressed_buttons & (PAD_UP | PAD_DOWN)) {
                buttons = &screen->repeat_ticks;
                *buttons = 0;
                buttons = &boot_pressed_buttons;
                pressed_buttons = buttons[0];
                if (pressed_buttons & PAD_UP) {
                    direction = -1;
                } else if (pressed_buttons & PAD_DOWN) {
                    direction = 1;
                }
            } else {
                repeat_ticks = screen->repeat_ticks;
                if (repeat_ticks >= 13) {
                    buttons = &screen->repeat_ticks;
                    *buttons = repeat_ticks - 4;
                    buttons = &boot_pad_state.held;
                    repeat_buttons = buttons[0];
                    if (repeat_buttons & PAD_UP) {
                        direction = -1;
                    } else if (repeat_buttons & PAD_DOWN) {
                        direction = 1;
                    }
                } else {
                    screen->repeat_ticks = repeat_ticks + 1;
                }
            }
        }
        if (direction != 0) {
            SD_Call_80063FF8(0x502);
            screen->selection =
                advance_card_menu_index_80058FF0(screen->selection, direction, 5);
            card_devkit_highlight_save_destination(screen);
        }
    }

    direction = card_devkit_poll_and_debounce_slot_state();
    card_dev_print_status();
    if (direction == CARD_STATUS_PENDING) {
        return;
    }
    if (direction == CARD_STATUS_READY) {
        return;
    }
    card_dev_release_save_destination_parts(NODE_HEADER(screen));
    create_card_dev_chooser(screen->request, screen->mode);
}
