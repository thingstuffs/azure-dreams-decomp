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
void initialize_panel_content_and_positions(S_800B19F8_0 *panel)
{
    S_800B19F8_1 *content = (S_800B19F8_1 *)panel;
    ((S_800B19F8_2 *)(content->unk_48))->unk_00 = (s32) money_panel_heading_sprite_commands;
    ((ItemMenuPartPosition *)(((S_800B19F8_2 *)(content->unk_48))->unk_04))->x = 0;
    ((ItemMenuPartPosition *)(((S_800B19F8_2 *)(content->unk_48))->unk_04))->y = 0;

    ((S_800B19F8_3 *)(content->unk_4C))->unk_00 = panel->unk_08;
    ((ItemMenuPartPosition *)(((S_800B19F8_3 *)(content->unk_4C))->unk_04))->x = 0;
    ((ItemMenuPartPosition *)(((S_800B19F8_3 *)(content->unk_4C))->unk_04))->y = 0xF;

    ((S_800B19F8_4 *)(content->unk_54))->unk_00 =
        (s32) decode_fullwidth_text(panel->unk_0C, money_label_text, 0);
    ((ItemMenuPartPosition *)(((S_800B19F8_4 *)(content->unk_54))->unk_04))->x = 0x43;
    ((ItemMenuPartPosition *)(((S_800B19F8_4 *)(content->unk_54))->unk_04))->y = 0x88;

    ((ItemMenuPartPosition *)(((S_800B19F8_5 *)(content->unk_50))->unk_04))->x = 0x67;
    ((ItemMenuPartPosition *)(((S_800B19F8_5 *)(content->unk_50))->unk_04))->y = 0x88;

    refresh_money_display(panel);
    func_800B18F8(panel->unk_08);
}

/* Stores the supplied first and second words in pair offsets 0 and 4. */
void store_pair_values(S_800B1B04_0 *pair, s32 first, s32 second) {
    pair->unk_00 = first;
    pair->unk_04 = second;
}

/* Set up the object, update its embedded records, and finalize it. */
void initialize_floating_number_widget_part(s32 object_addr, s32 setup_value, s32 update_value_1, s32 update_value_2) {
    store_pair_values((S_800B1B04_0 *)object_addr, setup_value, update_value_1);
    init_display_blocks_at_position(object_addr + 0x38, object_addr + 0x10, object_addr + 0x20, update_value_1, update_value_2);
    initialize_panel_content_and_positions((S_800B19F8_0 *)object_addr);
}

/* Initializes four nodes with a shared anchor and default data. */
void initialize_four_anchored_nodes(void *state)
{
    s32 node_index;
    s32 data_offset;
    s32 node_offset;
    s32 first_word;
    void *anchor;
    s32 *default_data;
    s32 *data_row;
    Node **node_slot;
    Node *node;

    node_index = 0;
    anchor = (u8 *)state + 0x20;
    do {
        default_data = display_block_defaults.words;
        node_slot = (Node **)((u8 *)state + node_index * 4);
        node_offset = 0x58 + node_index * 0x10;
        data_offset = 0x98 + node_index * 0x10;
        data_row = (s32 *)((u8 *)state + node_index * 0x10);
        node = (Node *)((u8 *)state + node_offset);
        node_slot[0x12] = node;
        node->data = (u8 *)state + data_offset;
        node_slot[0x12]->anchor = (first_word = display_block_defaults.words[0], anchor);
        data_row[0x26] = first_word;
        data_row[0x27] = default_data[1];
        data_row[0x28] = default_data[2];
        data_row[0x29] = default_data[3];
        node_index++;
    } while (node_index < 4);
}

/* Create an object with two buffers and initialize its state and position. */
void *create_floating_number_widget(s32 setup_value, s32 x, s32 y)
{
    ObjectNodeHeader *object;
    S_800B1BEC_0 *part;
    void *second_buffer;
    u16 object_flags;
    u32 global_flags;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        part = (u8 *)object + 0x20;
        part->unk_08 = allocate_node_body(0xCC);
        second_buffer = allocate_node_body(0xCC);
        part->unk_0C = second_buffer;

        if (part->unk_08 != 0 && second_buffer != 0) {
            object->sprite = (u8 *)object + 0x58;
            initialize_four_anchored_nodes(part);
            part->unk_44 = link_save_heading_draw_nodes((u8 *)object + 0x68);
            initialize_floating_number_widget_part((s32)part, setup_value, x, y);
            register_node(object, dungeon_menu_tag);
            object->update_callback = lower_value_toward_target;
        } else {
            flag_object_for_removal(part->unk_08);
            flag_object_for_removal(part->unk_0C);
            object_flags = object->flags | 0x8000;
            global_flags = ((u32)object_flag_block.flags) | 0x8000;
            object->flags = object_flags;
            object_flag_block.flags = global_flags;
        }
    }
    return object;
}
