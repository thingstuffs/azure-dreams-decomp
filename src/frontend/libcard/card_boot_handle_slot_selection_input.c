#include "frontend/libcard_callbacks_api.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "shared/game_work.h"

#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "slus.h"
#include "main.h"
#include "shared/pad_state.h"


/* Handle menu selection, directional repeat, and closing from controller input and update status. */
void card_boot_handle_slot_selection_input(CardSlotMenuState *object)
{
    s32 held_buttons;
    s32 pressed_buttons;
    s32 repeat_buttons;
    s32 selection_step;
    s32 repeat_ticks;
    s32 needs_refresh;
    s32 update_status;

    held_buttons = g_game_work.buttons;
    selection_step = 0;
    needs_refresh = selection_step;
    if (held_buttons != 0) {
        pressed_buttons = (g_game_work.pressed_buttons);
        if (pressed_buttons & PAD_CIRCLE) {
            SD_Call(AUDIO_CANCEL);
            card_boot_destroy_slot_selection_menu(NODE_HEADER(object));
            init_card_boot_request_object(object->request, 0);
            return;
        }
        if (pressed_buttons & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            if (object->slot_focus == 0) {
                set_record_pair_to_one(object);
                needs_refresh = 1;
            } else {
                card_boot_dispatch_selected_menu_action(object);
            }
        } else if (held_buttons & (PAD_UP | PAD_DOWN)) {
            if (pressed_buttons & (PAD_UP | PAD_DOWN)) {
                object->repeat_ticks = 0;
                pressed_buttons = (g_game_work.pressed_buttons);
                if (pressed_buttons & PAD_UP) {
                    selection_step = -1;
                } else if (pressed_buttons & PAD_DOWN) {
                    selection_step = 1;
                }
            } else {
                repeat_ticks = object->repeat_ticks;
                if (repeat_ticks >= 13) {
                    object->repeat_ticks = repeat_ticks - 4;
                    repeat_buttons = g_game_work.buttons;
                    if (repeat_buttons & PAD_UP) {
                        selection_step = -1;
                    } else if (repeat_buttons & PAD_DOWN) {
                        selection_step = 1;
                    }
                } else {
                    object->repeat_ticks = repeat_ticks + 1;
                }
            }
        } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (held_buttons & PAD_RIGHT) {
                object->slot_focus = 1;
            } else {
                object->slot_focus = 0;
            }
            needs_refresh = 1;
        }

        if (selection_step != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            if (object->slot_focus == 1) {
                object->selected_slot =
                    advance_index_with_single_wrap(object->selected_slot, selection_step, 5);
            } else {
                object->selected_command =
                    advance_index_with_single_wrap(object->selected_command, selection_step, 3);
            }
            card_boot_refresh_five_slot_selection(object);
        }
    }

    update_status = card_boot_debounce_card_status_events();
    no_op_card_stub();
    if (update_status != 0) {
        if (update_status != 1) {
            card_boot_destroy_slot_selection_menu(NODE_HEADER(object));
            init_card_boot_request_object(object->request, 0);
        }
    }

    if (needs_refresh != 0) {
        card_boot_refresh_five_slot_selection(object);
    }
    return;
}
