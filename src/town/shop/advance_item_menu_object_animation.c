#include "common.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/object.h"

/* Advance the object position and transition step, then invoke its callback. */
void advance_item_menu_object_animation(ItemMenuTransition *transition) {
    void (*callback)(ItemMenuTransition *);
    s32 scaled_x;
    s32 scaled_y;
    s32 scaled_z;
    ItemMenuDisplayBlock *display;

    display = transition->position_links.display;
    scaled_x = transition->delta_xy.low * transition->animation_step;
    display->x = transition->start_x + (scaled_x / 4);
    display = transition->position_links.display;
    scaled_y = transition->delta_xy.high * transition->animation_step;
    display->y = transition->start_y + (scaled_y / 4);
    display = transition->position_links.display;
    scaled_z = transition->delta_z * transition->animation_step;
    display->depth = transition->start_depth.low + (scaled_z / 4);
    transition->position_links.position->position.rotation_y =
        ((transition->animation_step * 256) - 0x400);
    transition->animation_step++;
    if (transition->animation_step >= 5) {
        NODE_HEADER(transition)->update_callback = &invoke_item_menu_node_callback;
    }
    callback = transition->callback;
    if (callback != 0) {
        /* The only callback ever installed here is tick_item_menu_selection_delay (by
         * change_item_menu_selection), which takes the display payload; tick clears the slot. */
        callback(transition);
    }
}
