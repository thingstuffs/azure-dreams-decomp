/* Floating number widget. */
#include "town/shop/floating_number_widget_g00612.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "town/shop/display_objects.h"
#include "town/shop.h"
#include "engine/audio/sequence.h"
#include "engine/resource.h"
#include "frontend/libcard.h"
#include "engine/text.h"

enum { MONEY_WIDGET_PART_COUNT = 4 };

/*
 * Sets up the money widget: places the heading, the value's frame, the money label and the amount, and shows the town
 * money.
 */
void initialize_panel_content_and_positions(FloatingNumberWidgetBody *widget)
{
    widget->parts[MONEY_WIDGET_HEADING]->handler = money_panel_heading_sprite_commands;
    widget->parts[MONEY_WIDGET_HEADING]->position->x = 0;
    widget->parts[MONEY_WIDGET_HEADING]->position->y = 0;

    widget->parts[MONEY_WIDGET_FRAME]->handler = widget->text_buffer;
    widget->parts[MONEY_WIDGET_FRAME]->position->x = 0;
    widget->parts[MONEY_WIDGET_FRAME]->position->y = 0xF;

    widget->parts[MONEY_WIDGET_LABEL]->handler = decode_fullwidth_text(widget->label_buffer, money_label_text,
                                                                       GLYPH_BASE_STYLE);
    widget->parts[MONEY_WIDGET_LABEL]->position->x = 0x43;
    widget->parts[MONEY_WIDGET_LABEL]->position->y = 0x88;

    widget->parts[MONEY_WIDGET_AMOUNT]->position->x = 0x67;
    widget->parts[MONEY_WIDGET_AMOUNT]->position->y = 0x88;

    refresh_money_display(widget);
    func_800B18F8(&widget->text_buffer->frame);
}

/* Store the supplied owner, which can be null, and the floating number widget's target X. */
void set_widget_owner_and_target_x(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 target_x) {
    widget->owner = owner;
    widget->target_x = target_x;
}

/* Save the owner and target X, start the panel 128 units to the right at the requested Y and fill in the money
 * display. */
void initialize_floating_number_widget_part(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 x, s32 y) {
    MenuPartCoordinate part_y;

    part_y.value = y;
    set_widget_owner_and_target_x(widget, owner, x);
    init_display_blocks_at_position(&widget->display_part, &widget->display_block, &widget->display_vector, x, part_y);
    initialize_panel_content_and_positions(widget);
}

/* Points the four part slots at their part records, gives each part its position block and the
 * body's shared display vector, and copies the display-block defaults into each position block. */
void initialize_four_anchored_nodes(FloatingNumberWidgetBody *widget)
{
    ItemMenuDisplayPosition *vector;
    ItemMenuPart *part;
    s32 node_index;
    s32 first_word;

    node_index = 0;
    vector = &widget->display_vector;
    while (node_index < MONEY_WIDGET_PART_COUNT) {
        widget->parts[node_index] = &widget->part_records[node_index];
        widget->parts[node_index]->position = &widget->part_blocks[node_index].fields;
        part = widget->parts[node_index];
        first_word = display_block_defaults.words[0];
        part->vector = vector;
        widget->part_blocks[node_index].words[0] = first_word;
        widget->part_blocks[node_index].words[1] = display_block_defaults.words[1];
        widget->part_blocks[node_index].words[2] = display_block_defaults.words[2];
        widget->part_blocks[node_index].words[3] = display_block_defaults.words[3];
        node_index++;
    }
}

/* The money widget allocates two equally sized packet buffers. */
enum MoneyWidgetBufferSize {
    MONEY_WIDGET_BUFFER_BYTES = 0xCC, /* Allocate space for the frame and amount, or for the decoded currency label */
};

/* Create a floating number widget; if its buffers cannot be allocated the node is marked for removal but still
 * returned. */
ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y)
{
    ObjectNodeHeader *object;
    FloatingNumberWidgetBody *widget;
    void *label_buffer;
    u32 global_flags;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        widget = NODE_BODY(object);
        widget->text_buffer = allocate_node_body(MONEY_WIDGET_BUFFER_BYTES);
        label_buffer = allocate_node_body(MONEY_WIDGET_BUFFER_BYTES);
        widget->label_buffer = label_buffer;

        if (widget->text_buffer != 0 && label_buffer != 0) {
            object->sprite = (SpriteFrameState *)&widget->display_part;
            initialize_four_anchored_nodes(widget);
            widget->display_part.next = link_save_heading_draw_nodes(widget->parts);
            initialize_floating_number_widget_part(widget, owner, x, y);
            register_node(object, draw_tinted_node_sprites_scratch);
            object->update_callback = lower_value_toward_target;
        } else {
            flag_object_for_removal(widget->text_buffer);
            flag_object_for_removal(widget->label_buffer);
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            object->flags |=
                NODE_REMOVE;
            object_flag_block.flags = global_flags;
        }
    }
    return object;
}
