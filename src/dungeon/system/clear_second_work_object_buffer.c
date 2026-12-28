#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"
#include "dungeon/item/itemwin.h"

/* Item window action: clears the text of the selection child of the window's view and reports success. */
s32 clear_item_view_editor_text(ItemWindowBody *window) {
    clear_object_buffer_and_state(get_item_view_selection_child(window->owner));
    return 1;
}
