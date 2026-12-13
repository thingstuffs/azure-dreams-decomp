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
    u16 old_value;
    s32 next_value;
    s32 delta_step;

    position = widget->display_part.position;
    old_value = position->x;
    next_value = old_value + 4;
    delta_step = (s16)old_value;
    delta_step += 4;
    delta_step -= widget->target_x;
    delta_step >>= 2;
    next_value += delta_step;
    position->x = next_value;

    if (widget->target_x + 0x80 < widget->display_part.position->x) {
        void *body;

        noop_release_notification(widget->parts[3]->handler);
        /* Both allocations are node bodies. Removal sets the flags just before each body. */
        body = widget->text_buffer;
        flag_object_for_removal(body);
        body = widget->label_buffer;
        flag_object_for_removal(body);
        NODE_HEADER(widget)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
