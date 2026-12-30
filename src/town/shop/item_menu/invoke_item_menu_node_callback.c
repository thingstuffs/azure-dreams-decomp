#include "common.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop/object.h"

/* Invoke the display payload's selection-delay callback when present. */
void invoke_item_menu_node_callback(ItemMenuTransition *transition) {
    if (transition->motion.callback != NULL) {
        transition->motion.callback(transition);
    }
}
