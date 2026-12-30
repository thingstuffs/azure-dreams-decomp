#include "common.h"
#include "dungeon/system.h"
#include "dungeon/menu/state.h"
#include "dungeon/item_view/name_editor_window.h"
#include "dungeon/menu.h"
#include "sdk/libc.h"

/* Stores the window's text for its item if it was changed, then sets the owning item view to be released. Returns 1. */
s32 store_item_text_if_changed(ItemWindowBody *window) {
    char *text;
    ItemViewBody *view;

    view = NODE_BODY(window->owner);
    text = get_editor_child_text(view->children[ITEM_VIEW_SELECTION]);
    if (strcmp(text, window->text_backup) != 0) {
        store_unique_text_record(text, window->item_kind, view->item_index);
    }
    install_mode_gated_callback(window->owner);
    return 1;
}
