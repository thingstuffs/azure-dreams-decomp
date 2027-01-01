#include "frontend/libcard_callbacks_api.h"
#include "frontend/libcard/slot_menu.h"
#include "shared/object_node.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus.h"
#include "main.h"
#include "shared/pad_state.h"

/* Handle copy destination input; reopen the card chooser when the card status is neither pending nor ready. */
void card_boot_update_copy_destination_selection(CardSlotMenuState *menu) {
    s32 selection_delta;
    s32 card_status;
    s32 repeat_timer;

    selection_delta = 0;
    if (g_game_work.controller.held != 0) {
        if (g_game_work.controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            (NODE_HEADER(menu))->update_callback = card_boot_resume_menu_after_slot_refresh;
        }
        if (g_game_work.controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            card_boot_check_copy_destination(menu);
        } else if (g_game_work.controller.held & (PAD_UP | PAD_DOWN)) {
            if (g_game_work.controller.pressed & (PAD_UP | PAD_DOWN)) {
                menu->repeat_ticks = 0;
                if (g_game_work.controller.pressed & PAD_UP) {
                    selection_delta = -1;
                } else if (g_game_work.controller.pressed & PAD_DOWN) {
                    selection_delta = 1;
                }
            } else {
                repeat_timer = menu->repeat_ticks;
                if (repeat_timer >= 13) {
                    menu->repeat_ticks = repeat_timer - 2;
                    if (g_game_work.controller.held & PAD_UP) {
                        selection_delta = -1;
                    } else if (g_game_work.controller.held & PAD_DOWN) {
                        selection_delta = 1;
                    }
                } else {
                    menu->repeat_ticks = repeat_timer + 1;
                }
            }
        }

        if (selection_delta != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selected_slot =
                advance_index_with_single_wrap(menu->selected_slot, selection_delta, CARD_SLOT_COUNT);
            card_boot_refresh_copy_slot_markers(menu);
        }
    }

    card_status = card_boot_debounce_card_status_events();
    noop_card_input_hook();
    if (card_status == CARD_STATUS_PENDING) {
        return;
    }
    if (card_status == CARD_STATUS_READY) {
        return;
    }
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    card_boot_create_or_reset_chooser(menu->request, CARD_REQUEST_MANAGE);
}
