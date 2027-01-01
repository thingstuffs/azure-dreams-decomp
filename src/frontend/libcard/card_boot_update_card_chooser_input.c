#include "shared/audio_commands.h"
#include "common.h"
#include "shared/runtime_dispatch.h"
#include "shared/object_node.h"
#include "frontend/libcard/card_chooser.h"
#include "shared/game_work.h"
#include "frontend/libcard/state.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard/interfaces.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "frontend/card.h"
#include "frontend/libcard.h"
#include "slus.h"
#include "main.h"
#include "dungeon/system.h"
#include "shared/pad_state.h"
#include "shared/object_node_flags.h"

/* Card chooser input: Circle leaves, Cross checks the selected card, left and right pick a card; also updates the
 * card presence display. */
void card_boot_update_card_chooser_input(CardChooserBody *menu) {
    s32 state_changed[2];
    CardChooserPresence *card_presence;
    s32 held_buttons;
    s32 pressed_buttons;
    s32 selection_changed;
    s32 selection;

    held_buttons = g_game_work.controller.held;
    selection_changed = 0;
    if (held_buttons != 0) {
        pressed_buttons = g_game_work.controller.pressed;
        if (pressed_buttons & PAD_CIRCLE) {
            ObjectNodeHeader *request;

            SD_Call(AUDIO_CANCEL);
            card_boot_destroy_card_chooser(NODE_HEADER(menu));
            card_boot_close_events_and_resume_timer();
            if (current_scene == SCENE_TITLE) {
                request_scene_dispatch_state(SCENE_TITLE);
            } else {
                create_deferred_resource_transition_task(DEFERRED_FADE_IN, 0, NULL, NULL);
                request = menu->request;
                request->flags |= NODE_TASK_DONE;
                if (menu->mode == CARD_REQUEST_DUNGEON_SAVE) {
                    restore_actor_blind_flag();
                }
            }
        } else if (pressed_buttons & PAD_CROSS) {
            SD_Call(AUDIO_MENU_CONFIRM);
            card_boot_select_channel_mode(menu->selected_channel);
            menu->status_callback_index = 0;
            NODE_HEADER(menu)->update_callback = card_boot_poll_card_chooser_status;
            return;
        } else if (held_buttons & (PAD_RIGHT | PAD_LEFT)) {
            if (held_buttons & PAD_LEFT) {
                selection = menu->selected_channel;
                if (selection != 0) {
                    selection_changed = 1;
                }
                menu->selected_channel = 0;
            } else {
                selection = menu->selected_channel;
                if (selection == 0) {
                    selection_changed = 1;
                }
                menu->selected_channel = 1;
            }
        }

        if (selection_changed != 0) {
            SD_Call(AUDIO_CURSOR_MOVE);
            card_boot_set_paired_choice_selection(menu->choices, menu->selected_channel);
        }
    }

    card_presence = card_boot_debounce_card_presence();
    state_changed[0] = card_presence->present[0] != menu->card_presence.present[0];
    state_changed[1] = card_presence->present[1] != menu->card_presence.present[1];
    menu->card_presence = *card_presence;
    card_boot_update_paired_choice_animations(menu->choices, card_presence->present, state_changed);
    noop_card_input_hook();
}
