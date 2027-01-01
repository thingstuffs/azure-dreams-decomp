/* Show fusion notices and handle confirmation and cancellation. Check the close signal for both fusion and item actions. */
/* Show fusion notices and handle confirmation and cancellation. Check the close signal for both fusion and item actions. */
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_fusion.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_selection.h"
#include "dungeon/data.h"
#include "engine/runtime.h"
#include "shared/audio_commands.h"
#include "engine/object.h"
#include "script_symbols.h"
#include "shared/game_work.h"
#include "slus.h"
#include "shared/pad_state.h"

/* Set up the fusion error message for a missing second familiar. */
void show_fusion_need_two(void) {
    set_message_mode(MESSAGE_MODE_MENU);
    call_message_mode_handler();
    show_message_and_wait_button(cached_fusion_need_two_message);
}

/* Show the error for a pair of familiars that cannot be fused. */
void show_fusion_invalid_pair(void) {
    set_message_mode(MESSAGE_MODE_MENU);
    call_message_mode_handler();
    show_message_and_wait_button(fusion_invalid_pair_message);
}

/* Open the text prompt for confirming or cancelling a fusion. */
void show_fusion_confirmation(void) {
    set_message_mode(MESSAGE_MODE_MENU);
    call_message_mode_handler();
    dispatch_two_choice_message(cached_fusion_confirm_message);
}

/* Close on the window signal or poll for cancellation. */
void check_fusion_close_signal(CachedFusionMenu *menu) {
    if (test_resident_bitmap_bit(sn_win_sw0) != 0) {
        clear_resident_bitmap_bit(sn_win_sw0);
        schedule_fusion_close(NODE_HEADER(menu));
    } else {
        poll_fusion_cancel(menu);
    }
}

/* Close the action menu on the window signal or poll for cancellation. */
void check_action_close_signal(CachedItemActionMenu *menu) {
    if (test_resident_bitmap_bit(sn_win_sw0) != 0) {
        clear_resident_bitmap_bit(sn_win_sw0);
        schedule_action_menu_close(NODE_HEADER(menu));
    } else {
        poll_cached_action_owner_cancel(menu);
    }
}

/* The window switch either confirms the fusion or schedules cancellation. */
void poll_fusion_confirmation(CachedFusionMenu *menu) {
    s32 result = poll_window_switch_flags();

    if (result != WINDOW_SWITCH_NONE) {
        if (result == WINDOW_SWITCH_FIRST) {
            selected_item_action_alias = MENU_REQUEST_FUSE;
            SD_Call(AUDIO_MENU_CONFIRM);
            schedule_fusion_cleanup(NODE_HEADER(menu));
        } else {
            SD_Call(AUDIO_CANCEL);
            schedule_fusion_close(NODE_HEADER(menu));
        }
    } else {
        poll_fusion_cancel(menu);
    }
}

/* Play the cancellation sound and schedule the fusion menu to close. */
void poll_fusion_cancel(CachedFusionMenu *menu) {
    if (g_game_work.controller.held != 0 && (g_game_work.controller.pressed & PAD_CIRCLE)) {
        SD_Call(AUDIO_CANCEL);
        schedule_fusion_close(NODE_HEADER(menu));
    }
}
