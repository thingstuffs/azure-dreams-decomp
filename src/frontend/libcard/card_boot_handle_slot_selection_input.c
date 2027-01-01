#include "frontend/libcard_callbacks_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "slus.h"
#include "main.h"
#include "shared/pad_state.h"
#include "frontend/card/save_operation.h"

/* Handle menu selection, directional repeat, and closing from controller input and update status. */
void card_boot_handle_slot_selection_input(CardSlotMenuState *menu) {
    s32 held_buttons;
    s32 pressed_buttons;
    s32 repeat_buttons;
    s32 selection_step;
    s32 repeat_ticks;
    s32 needs_refresh;
    s32 update_status;

    held_buttons = g_game_work.controller.held;
    selection_step = 0;
    needs_refresh = selection_step;
    if (held_buttons != 0) {
        pressed_buttons = g_game_work.controller.pressed;
        if (pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
            card_boot_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
            return;
        }
        if (pressed_buttons & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            if (menu->slot_focus == CARD_FOCUS_OPTIONS) {
                card_boot_focus_slot_list(menu);
                needs_refresh = 1;
            } else {
                card_boot_dispatch_selected_menu_action(menu);
            }
        } else if (held_buttons & (PAD_UP | PAD_DOWN)) {
            if (pressed_buttons & (PAD_UP | PAD_DOWN)) {
                menu->repeat_ticks = 0;
                if (g_game_work.controller.pressed & PAD_UP) {
                    selection_step = -1;
                } else if (g_game_work.controller.pressed & PAD_DOWN) {
                    selection_step = 1;
                }
            } else {
                repeat_ticks = menu->repeat_ticks;
                if (repeat_ticks >= 13) {
                    menu->repeat_ticks = repeat_ticks - 4;
                    repeat_buttons = g_game_work.controller.held;
                    if (repeat_buttons & PAD_UP) {
                        selection_step = -1;
                    } else if (repeat_buttons & PAD_DOWN) {
                        selection_step = 1;
                    }
                } else {
                    menu->repeat_ticks = repeat_ticks + 1;
                }
            }
        } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (held_buttons & PAD_RIGHT) {
                menu->slot_focus = CARD_FOCUS_SLOTS;
            } else {
                menu->slot_focus = CARD_FOCUS_OPTIONS;
            }
            needs_refresh = 1;
        }

        if (selection_step != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            if (menu->slot_focus == CARD_FOCUS_SLOTS) {
                menu->selected_slot =
                    advance_index_with_single_wrap(menu->selected_slot, selection_step, CARD_SLOT_COUNT);
            } else {
                menu->selected_command =
                    advance_index_with_single_wrap(menu->selected_command, selection_step, CARD_COMMAND_ROWS);
            }
            card_boot_refresh_five_slot_selection(menu);
        }
    }

    update_status = card_boot_debounce_card_status_events();
    noop_card_input_hook();
    if (update_status != CARD_STATUS_PENDING) {
        if (update_status != CARD_STATUS_READY) {
            card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
            card_boot_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
        }
    }

    if (needs_refresh != 0) {
        card_boot_refresh_five_slot_selection(menu);
    }
}
