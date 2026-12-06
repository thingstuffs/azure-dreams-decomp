#include "common.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "m2c_compat.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/object.h"

/* Advance the object position and transition step, then invoke its callback. */
void advance_item_menu_object_animation(ItemMenuTransition *object) {
    s32 next_step;
    void (*callback)(ItemMenuTransition *);
    s32 scaled_x;
    s32 scaled_y;
    s32 scaled_z;
    ItemMenuDisplayBlock *display;

    display = object->position_links.display;
    scaled_x = object->delta_xy.low * object->animation_step;
    display->x = (s16) (object->start_x + (scaled_x / 4));
    display = object->position_links.display;
    scaled_y = object->delta_xy.high * object->animation_step;
    display->y = (s16) (object->start_y + (scaled_y / 4));
    display = object->position_links.display;
    scaled_z = object->delta_z * object->animation_step;
    display->depth = (s16) (object->start_depth.low + (scaled_z / 4));
    object->position_links.position->position.rotation_y =
        (s16) ((object->animation_step * 256) - 0x400);
    next_step = object->animation_step + 1;
    object->animation_step = next_step;
    if (next_step >= 5) {
        NODE_HEADER(object)->update_callback = &invoke_item_menu_node_callback;
    }
    callback = object->callback;
    if (callback != 0) {
        /* The only callback ever installed here is tick_item_menu_selection_delay (by
         * change_item_menu_selection), which takes the display payload; tick clears the slot. */
        callback(object);
    }
}
