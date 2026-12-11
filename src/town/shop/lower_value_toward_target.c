#include "common.h"
#include "shared/object_node.h"
#include "town/shop.h"
#include "town/shop/floating_number_widget_g00612.h"

/* Lowers the display part's x toward the widget's target, or snaps to it and switches callbacks. */
void lower_value_toward_target(FloatingNumberWidgetBody *widget) {
    ItemMenuPartPosition *state;
    s32 target_value;
    s32 current_value;
    u16 current_bits;
    s32 adjustment;

    state = widget->display_part.position;
    target_value = widget->target_x;
    current_value = state->x;
    current_bits = ((u16)state->x);
    if (target_value < current_value) {
        adjustment = current_value + 4;
        adjustment = target_value - adjustment;
        adjustment >>= 2;
        state->x = current_bits + adjustment;
    } else {
        /* BYTES: the low half of target_x is read again as its own halfword; storing target_value changes the compiled code. */
        state->x = *(u16 *)&widget->target_x;
        NODE_HEADER(widget)->update_callback = refresh_money_display;
    }

    refresh_money_display(widget);
}
