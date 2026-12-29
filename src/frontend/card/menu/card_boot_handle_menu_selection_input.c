#include "shared/pad_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/menu.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"








/* Card chooser input: left or right picks the card, Circle confirms, Cross leaves. Also tracks which cards are
 * present and reports their status. */
void card_boot_handle_menu_selection_input(CardChooserBody *menu)
{
    s32 state_changed[2];
    s32 *card_presence;
    s32 buttons;
    s32 button_flags;
    s32 selection_changed;
    s32 old_selection;

    buttons = boot_pad_state.held;
    selection_changed = 0;
    if (buttons != 0) {
        button_flags = boot_pad_state.pressed;
        if (button_flags & PAD_CROSS) {
            ObjectNodeHeader *linked_object;

            SD_Call_80063FF8(AUDIO_CANCEL);
            release_devkit_node_handles(NODE_HEADER(menu));
            card_dev_effect_mode = 2;
            card_dev_close_events();
            begin_card_chooser_exit_transition_8003FD58(0, 0xF, 0, 0);
            linked_object = menu->request;
            linked_object->flags |= NODE_TASK_DONE;
        } else if (button_flags & PAD_CIRCLE) {
            SD_Call_80063FF8(AUDIO_ACCEPT);
            set_card_selection_state(menu->selected_channel);
            menu->status_callback_index = 0;
            NODE_HEADER(menu)->update_callback = card_boot_poll_card_status_and_dispatch;
            return;
        } else if (buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (buttons & PAD_LEFT) {
                old_selection = menu->selected_channel;
                menu->selected_channel = 0;
                if (old_selection != 0) {
                    selection_changed = 1;
                }
            } else {
                old_selection = menu->selected_channel;
                if (old_selection == 0) {
                    selection_changed = 1;
                }
                menu->selected_channel = 1;
            }
        }

        if (selection_changed != 0) {
            SD_Call_80063FF8(AUDIO_CURSOR_MOVE);
            card_dev_set_slot_value_checked(menu->choices, menu->selected_channel);
        }
    }

    card_presence = card_devkit_debounce_channel_status();
    state_changed[0] = card_presence[0] != menu->card_presence.first;
    state_changed[1] = card_presence[1] != menu->card_presence.second;
    __builtin_memcpy(&menu->card_presence, card_presence, sizeof(menu->card_presence));
    card_dev_refresh_slot_outputs(menu->choices, card_presence, state_changed);
    card_diagnostic_printf_8003FA78(dev_card_first_status_format, dev_card_channel_status_names[card_presence[0]]);
    card_diagnostic_printf_8003FA78(dev_card_second_status_format, dev_card_channel_status_names[card_presence[1]]);
    card_dev_print_status();

}
