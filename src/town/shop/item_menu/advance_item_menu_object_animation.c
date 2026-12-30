#include "common.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/object.h"
#include "shared/direction.h"

/* Advance the object position and transition step, then invoke its callback. */
void update_item_menu_object_animation(ItemMenuTransition *transition) {
    void (*callback)(ItemMenuTransition *);
    s32 scaled_x;
    s32 scaled_y;
    s32 scaled_z;
    ItemMenuDisplayBlock *display;

    display = transition->position_links.display;
    scaled_x = transition->motion.distance_x * transition->motion.opening_ticks;
    display->x = transition->motion.initial_x + (scaled_x / 4);
    display = transition->position_links.display;
    scaled_y = transition->motion.distance_y * transition->motion.opening_ticks;
    display->y = transition->motion.initial_y + (scaled_y / 4);
    display = transition->position_links.display;
    scaled_z = transition->motion.distance_depth * transition->motion.opening_ticks;
    display->depth = transition->motion.initial_depth + (scaled_z / 4);
    transition->position_links.position->position.rotation_y =
        ((transition->motion.opening_ticks * 256) - ANGLE_QUARTER_TURN);
    transition->motion.opening_ticks++;
    if (transition->motion.opening_ticks >= 5) {
        NODE_HEADER(transition)->update_callback = &invoke_item_menu_node_callback;
    }
    callback = transition->motion.callback;
    if (callback != NULL) {
        /* The only callback ever installed here is tick_item_menu_selection_delay (by
         * change_item_menu_selection), which takes the display payload; tick clears the slot. */
        callback(transition);
    }
}
