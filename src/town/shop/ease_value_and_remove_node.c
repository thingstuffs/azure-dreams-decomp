#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/resource.h"
#include "town/shop.h"
#include "town/map/display_fade_g00643.h"
#include "town/shop/floating_number_widget_g00612.h"

/* Slide the money panel out, then release both buffers and the widget. */
void ease_value_and_remove_node(FloatingNumberWidgetBody *widget)
{
    ItemMenuPartPosition *position;
    u16 old_x;
    s32 next_x;
    s32 delta_step;

    position = widget->display_part.position;
    old_x = position->x;
    next_x = old_x + 4;
    delta_step = (s16)old_x;
    delta_step += 4;
    delta_step -= widget->target_x;
    delta_step >>= 2;
    next_x += delta_step;
    position->x = next_x;

    if (widget->target_x + 0x80 < widget->display_part.position->x) {
        void *body;

        noop_release_notification(widget->parts[MONEY_WIDGET_LABEL]->handler);
        /* Both allocations are node bodies. Removal sets the flags just before each body. */
        body = widget->text_buffer;
        flag_object_for_removal(body);
        body = widget->label_buffer;
        flag_object_for_removal(body);
        NODE_MARK_REMOVE(widget);
    }
}
