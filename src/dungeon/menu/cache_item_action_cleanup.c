/* Restore or remove the selection menu when an item dialog closes, and handle cancellation of a standalone floor exit prompt. */
/* Restore or remove the selection menu when an item dialog closes, and handle cancellation of a standalone floor exit prompt. */
#include "dungeon/menu_cache_close.h"
#include "dungeon/menu_cache_selection.h"
#include "shared/audio_commands.h"
#include "shared/game_work.h"
#include "slus.h"
#include "shared/pad_state.h"

void queue_action_cleanup_message(CachedItemActionMenu *menu) {
    enqueue_script_message_command();
}

ObjectNodeHeader *release_action_node(ObjectNodeHeader *node) {
    CachedItemActionMenu *menu = NODE_BODY(node);

    queue_action_cleanup_message(menu);
    return remove_menu_and_get_owner(node, &menu->owner);
}

/* When the owner's selection menu is ready, mark this menu for removal. */
ObjectNodeHeader *ensure_action_close(CachedItemActionMenu *menu) {
    ObjectNodeHeader *selection = ensure_selection_menu_and_register_draw(menu->owner);

    if (selection != NULL) {
        NODE_MARK_REMOVE(menu);
    }
    return selection;
}

void start_action_close(CachedItemActionMenu *menu) {
    queue_action_cleanup_message(menu);
    if (ensure_action_close(menu) == NULL) {
        NODE_HEADER(menu)->update_callback = (void (*)())ensure_action_close;
    }
}

void close_item_action_menus(ObjectNodeHeader *node) {
    CachedItemActionMenu *menu = NODE_BODY(node);

    release_action_node(node);
    remove_selection_menu_and_owner(menu->owner);
}

void poll_action_notice_cancel(CachedItemActionMenu *body) {
    if (g_game_work.controller.held != 0 && (g_game_work.controller.pressed & PAD_CIRCLE) != 0) {
        SD_Call(AUDIO_CANCEL);
        enqueue_script_message_command();
        NODE_MARK_REMOVE(body);
    }
}

void schedule_action_menu_close(ObjectNodeHeader *node) {
    node->update_callback = start_action_close;
}
