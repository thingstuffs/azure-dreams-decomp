#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"
#include "dungeon/item/itemwin.h"

/* Item window action: clears the text of the selection child of the window's view and reports success. */
s32 clear_second_work_object_buffer(ItemWindowBody *window) {
    clear_object_buffer_and_state(get_second_work_value(window->owner));
    return 1;
}
