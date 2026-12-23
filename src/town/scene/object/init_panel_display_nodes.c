#include "common.h"
#include "town/scene/collection.h"
#include "town/scene/dialogue.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"
#include "town/minigame/position.h"
#include "town/data.h"





extern void advance_delayed_panel_line(SceneTileObject *);


/* Initializes the town display nodes, panel lines, and content entries. */
s32 init_panel_display_nodes(void) {
    char **content_ptr;
    s16 content_x;
    char *score_label;
    char *content;
    TownCollectionText content_record;
    SceneTileObject rect_record;
    s16 *clear_entry;
    s16 *offset_entry;
    s32 remaining;
    s32 initial_offset;
    s16 line_x;
    s32 color_or_flags;
    ObjectNodeHeader *node;
    TownCollectionSequence *root;
    SpriteFrameState *render_state;
    TownCollectionActor *actor;

    root = 0;
    SD_Call_80058F88(0x704);
    func_800351A8(0x3C, 0);
    func_800351A8(0x3D, 0);
    node = allocate_list_node_800374FC(1, &scene_object_factory_data);
    if (node != 0) {
        root = NODE_BODY(node);
        node->update_callback = run_collection_round_sequence;
    }
    node = allocate_list_node_800374FC(0x136, &scene_object_factory_data);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null root part
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    root->owner = node;
    if (node != 0) {
        node->update_callback = update_collection_actor;
        register_node_8003BC18(node, score_sprite_draw_callback_address);
        render_state = node->sprite;
        node->position->x.v = 0x03A00000;
        node->position->y.v = 0x01E00000;
        node->position->z.v = 0x00200000;
        actor = NODE_BODY(node);
        actor->sequence = root;
        render_state->scale_x = render_state->scale_y = ONE;
        select_record_entry_and_value_80034A1C(render_state, collection_actor_jump_frames, 0);
        render_state->color.word = COLOR_NEUTRAL;
        func_8023FAE8(NODE_BODY(node), node->position, collection_actor_collision_bounds);
    }

    remaining = 7;
    initial_offset = 0x30;
    offset_entry = collection_round_score_texts_tail;
    clear_entry = collection_round_item_counts_tail;
    while (remaining >= 0) {
        *clear_entry = 0;
        *offset_entry = initial_offset;
        offset_entry--;
        remaining--;
        clear_entry--;
    }

    color_or_flags = 0x00404040;
    rect_record.panel.color = color_or_flags;
    color_or_flags = rect_record.panel.flags;
    *(s32 *)collection_total_score_text = 0x3020;
    rect_record.panel.x = 0x30;
    rect_record.panel.y = 0xA0;
    rect_record.panel.width = 0xE0;
    rect_record.panel.height = 0x22;
    rect_record.panel.blend_mode = 2;
    rect_record.state = 0;
    rect_record.delay = 0x10;
    rect_record.linked = root;
    color_or_flags |= 3;
    rect_record.panel.flags = color_or_flags;
    create_object_payload_registers_callback(fade_panel_after_linked_flag, &rect_record);

    rect_record.panel.y = 0xA2;
    rect_record.panel.width = 1;
    rect_record.panel.height = 0x1E;
    rect_record.panel.blend_mode = 0;
    rect_record.panel.color = 0x00808080;
    rect_record.state = 0;
    rect_record.linked = root;
    rect_record.panel.flags |= 0xFFFD;
    remaining = 8;
    line_x = 0xE0;
    while (remaining >= 0) {
        rect_record.panel.x = line_x;
        create_object_payload_registers_callback(advance_delayed_panel_line, &rect_record);
        remaining--;
        line_x -= 0x10;
    }

    rect_record.panel.x = 0x32;
    rect_record.panel.y = 0xB0;
    rect_record.panel.width = 0xDC;
    rect_record.panel.height = 1;
    create_object_payload_registers_callback(advance_delayed_panel_line, &rect_record);

    color_or_flags = 0x00808080;
    content_record.color = color_or_flags;
    score_label = collection_score_label_pointer;
    content_record.x = 0x34;
    content_record.y = 0xB6;
    content_record.style = 3;
    content_record.flags = 2;
    content_record.clut = 0x7C80;
    content_record.state = 0;
    content_record.timer = 0x10;
    content_record.sequence = root;
    content_record.text = score_label;
    allocate_record_and_store_three_blocks(retire_older_panel_text_on_completion, &content_record);

    content_record.y = 0xA4;
    remaining = 8;
    content_x = 0xE4;
    content_ptr = collection_header_label_ptrs_tail;
    while (remaining >= 0) {
        TownCollectionTextUpdate entry_template;

        entry_template = retire_older_panel_text_on_completion;
        content = *content_ptr;
        content_record.x = content_x;
        content_record.text = content;
        allocate_record_and_store_three_blocks(entry_template, &content_record);
        content_x -= 0x10;
        content_ptr--;
        remaining--;
    }

    content_record.x = 0xF4;
    content_record.y = 0xB6;
    content_record.text = collection_total_score_text;
    allocate_record_and_store_three_blocks(update_panel_aggregate_value, &content_record);
    return 0;
}
