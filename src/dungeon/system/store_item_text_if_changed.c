#include "common.h"
#include "m2c_compat.h"
#include "dungeon/system.h"
#include "dungeon/menu/state.h"
#include "dungeon/item/itemwin.h"
#include "sdk/libc.h"

s32 get_work_value_third();                             /* extern */

/* Process changed text, then finalize its context. */
s32 store_item_text_if_changed(ItemWindowBody *window) {
    char *text;
    ItemViewBody *view;

    view = NODE_BODY(window->owner);
    text = (char *)(unsigned long)get_work_value_third(view->children[ITEM_VIEW_SELECTION]);
    if (strcmp(text, window->text_backup) != 0) {
        store_unique_text_record(text, window->item_kind, view->item_index);
    }
    install_mode_gated_callback(window->owner);
    return 1;
}
