/* Schedule party panel changes after messages and handle cancellation of party and item action menus. */
/* Schedule party panel changes after messages and handle cancellation of party and item action menus. */
#include "dungeon/menu_cache_selection.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_party_menu.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "slus.h"
#include "shared/pad_state.h"

/* Queue the script message and schedule removal of the familiar behavior panel on the next update. */
void queue_menu_message(ObjectNodeHeader *node) {
    if (node != NULL) {
        enqueue_script_message_command();
        node->update_callback = remove_familiar_behavior_panel;
    }
}

/* Queue a script message and hand the menu over to finish_party_preview. */
void queue_menu_restore_message(ObjectNodeHeader *node) {
    if (node != NULL) {
        enqueue_script_message_command();
        node->update_callback = finish_party_preview;
    }
}

/* Run the message mode handler and hand over to open_party_behavior_panel for the next update. */
void schedule_party_behavior_panel(ObjectNodeHeader *node) {
    if (node != NULL) {
        call_message_mode_handler();
        node->update_callback = open_party_behavior_panel;
    }
}

/* Play the cancellation sound and schedule the owning node to close. */
void poll_party_menu_cancel(CachedPartyMenu *menu) {
    if (g_game_work.controller.held != 0 && (g_game_work.controller.pressed & PAD_CIRCLE)) {
        SD_Call(AUDIO_CANCEL);
        schedule_party_menu_close(NODE_HEADER(menu));
    }
}

/* Play the cancellation sound and schedule the action menu to close. */
void poll_cached_action_owner_cancel(CachedItemActionMenu *menu) {
    if (g_game_work.controller.held != 0 && (g_game_work.controller.pressed & PAD_CIRCLE)) {
        SD_Call(AUDIO_CANCEL);
        schedule_action_menu_close(NODE_HEADER(menu));
    }
}
