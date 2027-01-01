#include "shared/audio_commands.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/game_work.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/resource.h"
#include "slus.h"
#include "frontend/libcard/save_menu.h"
#include "main.h"
#include "shared/pad_state.h"

/* Handles menu navigation with button repeat and dispatches the selected action. */
void card_boot_update_save_slot_menu_input(CardSaveMenuBody *menu) {
    s32 held_buttons;
    s32 direction;
    s32 card_status;
    s32 repeat_ticks;

    held_buttons = g_game_work.controller.held;
    direction = 0;
    if (held_buttons != 0) {
        if (g_game_work.controller.pressed & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            card_boot_remove_save_menu(NODE_HEADER(menu));
            card_boot_create_or_reset_chooser(menu->request, menu->mode);
            return;
        }
        if (g_game_work.controller.pressed & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            route_save_slot_validation(menu);
        } else {
            if (held_buttons & (PAD_UP | PAD_DOWN)) {
                if (g_game_work.controller.pressed & (PAD_UP | PAD_DOWN)) {
                    menu->repeat_ticks = 0;
                    if (g_game_work.controller.pressed & PAD_UP) {
                        direction = -1;
                    } else if (g_game_work.controller.pressed & PAD_DOWN) {
                        direction = 1;
                    }
                } else {
                    repeat_ticks = menu->repeat_ticks;
                    if (repeat_ticks >= 13) {
                        menu->repeat_ticks = repeat_ticks - 4;
                        if (g_game_work.controller.held & PAD_UP) {
                            direction = -1;
                        } else if (g_game_work.controller.held & PAD_DOWN) {
                            direction = 1;
                        }
                    } else {
                        menu->repeat_ticks = repeat_ticks + 1;
                    }
                }
            }
        }
        if (direction != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            menu->selection =
                advance_index_with_single_wrap(menu->selection, direction, CARD_SLOT_COUNT);
            card_boot_highlight_selected_save_slot(menu);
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

    card_boot_remove_save_menu(NODE_HEADER(menu));
    card_boot_create_or_reset_chooser(menu->request, menu->mode);
}
