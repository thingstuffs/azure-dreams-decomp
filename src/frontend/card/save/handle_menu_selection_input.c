#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "shared/pad_state.h"
#include "frontend/card/server_aliases.h"
#include "shared/audio_commands.h"

extern s32 boot_pressed_buttons;

/* Handles menu selection, held-button repeats, and menu exit. */
void handle_menu_selection_input(CardDevSaveDestinationScreen *screen) {
    s32 held_buttons;
    s32 pressed_buttons;
    s32 direction;
    s32 card_status;
    s32 repeat_ticks;
    s32 repeat_buttons;
    s32 *buttons_or_ticks;

    buttons_or_ticks = &boot_pad_state.held;
    held_buttons = buttons_or_ticks[0];
    direction = 0;
    if (held_buttons != 0) {
        buttons_or_ticks = &boot_pressed_buttons;
        pressed_buttons = buttons_or_ticks[0];
        if (pressed_buttons & PAD_CROSS) {
            card_server_SD_Call(AUDIO_CANCEL);
            card_dev_release_save_destination_parts(NODE_HEADER(screen));
            card_dev_create_or_reset_chooser(screen->request, screen->mode);
            return;
        }
        if (pressed_buttons & PAD_CIRCLE) {
            card_server_SD_Call(AUDIO_ACCEPT);
            route_save_destination_choice(screen);
        } else if (held_buttons & (PAD_UP | PAD_DOWN)) {
            if (pressed_buttons & (PAD_UP | PAD_DOWN)) {
                buttons_or_ticks = &screen->repeat_ticks;
                *buttons_or_ticks = 0;
                buttons_or_ticks = &boot_pressed_buttons;
                pressed_buttons = buttons_or_ticks[0];
                if (pressed_buttons & PAD_UP) {
                    direction = -1;
                } else if (pressed_buttons & PAD_DOWN) {
                    direction = 1;
                }
            } else {
                repeat_ticks = screen->repeat_ticks;
                if (repeat_ticks >= 13) {
                    buttons_or_ticks = &screen->repeat_ticks;
                    *buttons_or_ticks = repeat_ticks - 4;
                    buttons_or_ticks = &boot_pad_state.held;
                    repeat_buttons = buttons_or_ticks[0];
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
            card_server_SD_Call(AUDIO_CURSOR_MOVE);
            screen->selection =
                card_server_advance_index_with_single_wrap(screen->selection, direction, CARD_SLOT_COUNT);
            card_devkit_highlight_save_destination(screen);
        }
    }

    card_status = card_devkit_poll_and_debounce_slot_state();
    card_dev_print_status();
    if (card_status == CARD_STATUS_PENDING) {
        return;
    }
    if (card_status == CARD_STATUS_READY) {
        return;
    }
    card_dev_release_save_destination_parts(NODE_HEADER(screen));
    card_dev_create_or_reset_chooser(screen->request, screen->mode);
}
