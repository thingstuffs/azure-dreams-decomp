#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/server_aliases.h"
#include "shared/pad_buttons.h"
#include "shared/audio_commands.h"

/* Navigate four management options or five save slots and refresh the selection. Circle enters slot selection or
 * runs the option, and Cross returns to the card chooser. */
void card_dev_handle_load_and_manage_input(CardSaveOperationBody *menu) {
    s32 held_buttons;
    s32 repeat_buttons;
    s32 pressed_buttons;
    s32 direction;
    s32 card_status;
    s32 needs_refresh;
    s32 ticks;
    s32 *repeat_ticks = &menu->repeat_ticks;

    held_buttons = boot_held_buttons;
    direction = 0;
    needs_refresh = 0;
    if (held_buttons != 0) {
        pressed_buttons = boot_pressed_buttons;
        if (pressed_buttons & PAD_CROSS) {
            card_server_SD_Call(AUDIO_CANCEL);
            release_card_screen_parts(NODE_HEADER(menu));
            card_dev_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
            return;
        } else if (pressed_buttons & PAD_CIRCLE) {
            card_server_SD_Call(AUDIO_ACCEPT);
            if (menu->slot_mode == CARD_FOCUS_OPTIONS) {
                card_dev_set_save_menu_slot_mode(menu);
                needs_refresh = 1;
            } else {
                card_dev_dispatch_save_option(menu);
            }
        } else if (held_buttons & (PAD_UP | PAD_DOWN)) {
            if (pressed_buttons & (PAD_UP | PAD_DOWN)) {
                *repeat_ticks = 0;
                pressed_buttons = boot_pressed_buttons;
                if (pressed_buttons & PAD_UP) {
                    direction = -1;
                } else if (pressed_buttons & PAD_DOWN) {
                    direction = 1;
                }
            } else {
                ticks = *repeat_ticks;
                if (ticks >= 13) {
                    *repeat_ticks = ticks - 4;
                    repeat_buttons = boot_held_buttons;
                    if (repeat_buttons & PAD_UP) {
                        direction = -1;
                    } else if (repeat_buttons & PAD_DOWN) {
                        direction = 1;
                    }
                } else {
                    *repeat_ticks = ticks + 1;
                }
            }
        } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (held_buttons & PAD_RIGHT) {
                menu->slot_mode = CARD_FOCUS_SLOTS;
            } else {
                menu->slot_mode = CARD_FOCUS_OPTIONS;
            }
            needs_refresh = 1;
        }

        if (direction != 0) {
            card_server_SD_Call(AUDIO_CURSOR_MOVE);
            if (menu->slot_mode == CARD_FOCUS_SLOTS) {
                menu->entry_index = card_server_advance_index_with_single_wrap(menu->entry_index, direction,
                                                                               CARD_SLOT_COUNT);
            } else {
                menu->option_index = card_server_advance_index_with_single_wrap(menu->option_index, direction,
                                                                                CARD_OPTION_COUNT);
            }
            card_devkit_refresh_save_slot_selection(menu);
        }
    }

    card_status = card_devkit_poll_and_debounce_slot_state();
    card_dev_print_status();
    if (card_status != CARD_STATUS_PENDING) {
        if (card_status != CARD_STATUS_READY) {
            release_card_screen_parts(NODE_HEADER(menu));
            card_dev_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
        }
    }
    if (needs_refresh != 0) {
        card_devkit_refresh_save_slot_selection(menu);
    }
}
