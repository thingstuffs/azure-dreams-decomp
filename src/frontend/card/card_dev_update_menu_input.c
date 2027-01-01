#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "frontend/card/server_aliases.h"
#include "shared/pad_buttons.h"
#include "shared/audio_commands.h"

extern volatile s32 boot_pad_state;
extern volatile s32 boot_pressed_buttons;

/* Per-frame menu step: handle the pad's edge/repeat flags, move the cursor and run the post-step hooks. */
void card_dev_update_copy_destination_selection(CardSaveOperationBody *root) {
    s32 direction = 0;
    s32 *repeat_ticks = &root->repeat_ticks;
    s32 held_buttons;
    s32 pad_state;
    s32 pressed_buttons;
    s32 ticks;
    s32 entry_index;
    s32 pressed_direction;
    s32 next_ticks;
    s32 card_status;

    held_buttons = boot_pad_state;
    if (held_buttons != 0) {
        s32 pressed;
        s32 direction_buttons;

        pressed = boot_pressed_buttons;
        if (pressed & PAD_CROSS) {
            card_server_SD_Call(AUDIO_CANCEL);
            NODE_HEADER(root)->update_callback = refresh_save_slot_selection_and_resume_menu_input;
        }
        pressed_buttons = boot_pressed_buttons;
        if (pressed_buttons & PAD_CIRCLE) {
            card_server_SD_Call(AUDIO_ACCEPT);
            card_dev_check_copy_destination(root);
        } else {
            direction_buttons = boot_pad_state;
            if (direction_buttons & (PAD_UP | PAD_DOWN)) {
                pressed_direction = pressed_buttons & (PAD_UP | PAD_DOWN);
                if (pressed_direction != 0) {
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
                        next_ticks = ticks - 2;
                        *repeat_ticks = next_ticks;
                        pad_state = boot_pad_state;
                        if (pad_state & PAD_UP) {
                            direction = -1;
                        } else if (pad_state & PAD_DOWN) {
                            direction = 1;
                        }
                    } else {
                        next_ticks = ticks + 1;
                        *repeat_ticks = next_ticks;
                    }
                }
            }
        }

        if (direction != 0) {
            card_server_SD_Call(AUDIO_CURSOR_MOVE);
            entry_index = card_server_advance_index_with_single_wrap(root->entry_index, direction, CARD_SLOT_COUNT);
            root->entry_index = entry_index;
            card_devkit_refresh_save_slot_pair_highlights(root);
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
    release_card_screen_parts(NODE_HEADER(root));
    card_dev_create_or_reset_chooser(root->request, CARD_REQUEST_MANAGE);
}
