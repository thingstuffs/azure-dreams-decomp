#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/item_view/name_text_editor.h"
#include "dungeon/item_view/name_editor_window.h"

/* Item window action: clears the text of the selection child of the window's view and reports success. */
s32 clear_item_view_editor_text(ItemWindowBody *window) {
    clear_text_editor_and_reset_cursor(get_item_view_selection_child(window->owner));
    return 1;
}
