/* Floating number widget. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B41D8, CL:town/func_800B4200, CL:town/func_800B4298, CL:town/func_800B43B0, CL:town/func_800B4410. */
#include "town/shop/floating_number_widget_g00612.h"
#include "shared/object_node.h"
#include "town/shop/display_objects.h"
#include "town/shop.h"
#include "engine/audio/sequence.h"
#include "engine/resource.h"
#include "frontend/libcard.h"

/*
 * Binds the panel heading, supplied value, and decoded fullwidth text to their display records,
 * positions the heading and value at Y zero/15 and the lower text at X 0x43/0x67, Y 0x88, and
 * refreshes both numeric displays.
 */
void initialize_panel_content_and_positions(FloatingNumberWidgetBody *widget)
{
    widget->parts[0]->handler = money_panel_heading_sprite_commands;
    widget->parts[0]->position->x = 0;
    widget->parts[0]->position->y = 0;

    widget->parts[1]->handler = widget->text_buffer;
    widget->parts[1]->position->x = 0;
    widget->parts[1]->position->y = 0xF;

    widget->parts[3]->handler = decode_fullwidth_text(widget->label_buffer, money_label_text, 0);
    widget->parts[3]->position->x = 0x43;
    widget->parts[3]->position->y = 0x88;

    widget->parts[2]->position->x = 0x67;
    widget->parts[2]->position->y = 0x88;

    refresh_money_display(widget);
    func_800B18F8(widget->text_buffer);
}

/* Stores the creator's node and the target x position in the widget body. */
void store_pair_values(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 target_x) {
    widget->owner = owner;
    widget->target_x = target_x;
}

/* Set up the object, update its embedded records, and finalize it. */
void initialize_floating_number_widget_part(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 x, s32 y) {
    store_pair_values(widget, owner, x);
    init_display_blocks_at_position(&widget->display_part, &widget->display_position, &widget->display_vector, x, y);
    initialize_panel_content_and_positions(widget);
}

/* Points the four part slots at their part records, gives each part its position block and the
 * body's shared display vector, and copies the display-block defaults into each position block. */
void initialize_four_anchored_nodes(FloatingNumberWidgetBody *widget)
{
    s32 node_index;
    s32 first_word;
    ItemMenuDisplayPosition *anchor;
    s32 *default_data;
    ItemMenuPart *node;

    node_index = 0;
    anchor = &widget->display_vector;
    do {
        default_data = display_block_defaults.words;
        widget->parts[node_index] = node = &widget->part_records[node_index];
        node->position = &widget->part_positions[node_index];
        widget->parts[node_index]->vector = (first_word = display_block_defaults.words[0], anchor);
        widget->part_positions[node_index].color.word = first_word;
        ((s32 *)&widget->part_positions[node_index])[1] = default_data[1];
        ((s32 *)&widget->part_positions[node_index])[2] = default_data[2];
        ((s32 *)&widget->part_positions[node_index])[3] = default_data[3];
        node_index++;
    } while (node_index < 4);
}

/* Create an object with two buffers and initialize its state and position. */
ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y)
{
    ObjectNodeHeader *object;
    FloatingNumberWidgetBody *widget;
    void *second_buffer;
    u16 object_flags;
    u32 global_flags;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        widget = NODE_BODY(object);
        widget->text_buffer = allocate_node_body(0xCC);
        second_buffer = allocate_node_body(0xCC);
        widget->label_buffer = second_buffer;

        if (widget->text_buffer != 0 && second_buffer != 0) {
            object->sprite = (SpriteFrameState *)&widget->display_part;
            initialize_four_anchored_nodes(widget);
            /* The chain linker (frontend file) returns its own record for the head part. */
            widget->display_part.next = (ItemMenuPart *)link_save_heading_draw_nodes(widget->parts);
            initialize_floating_number_widget_part(widget, owner, x, y);
            register_node(object, dungeon_menu_tag);
            object->update_callback = lower_value_toward_target;
        } else {
            flag_object_for_removal(widget->text_buffer);
            flag_object_for_removal(widget->label_buffer);
            object_flags = object->flags | 0x8000;
            global_flags = ((u32)object_flag_block.flags) | 0x8000;
            object->flags = object_flags;
            object_flag_block.flags = global_flags;
        }
    }
    return object;
}
