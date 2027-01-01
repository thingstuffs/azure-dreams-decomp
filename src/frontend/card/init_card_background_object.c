#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard.h"

/* Create or reset the card background object and initialize its callback. */
ObjectNodeHeader *init_card_background_object(ObjectNodeHeader *owner, s32 *selection_flag) {
    ObjectNodeHeader *base;
    CardBackgroundBody *obj;

    base = &card_background_object.node;
    obj = NODE_BODY(base);

    if (card_server_find_active_list_node(base) == 0) {
        base = card_server_initialize_scene_object_in_buffer(0, base, 0xC9);
        if (base == NULL) {
            card_server_printf(card_background_assert_format, card_background_assert_filename, 0x17A);
            card_server_exit(1);
        }
        card_server_register_node(base, card_dev_render_panel_hierarchy);
    } else {

        card_dev_mark_node_for_removal(NODE_HEADER(obj));
        card_background_object.node.flags &= 0x7FFF;
        card_server_bzero(obj, 0x304);
    }
    card_dev_draw_context[0].draw.b0 = 8;
    card_dev_draw_context[1].draw.b0 = 8;
    card_background_init_entry_tables(obj, 7);
    base->sprite = (struct SpriteFrameState *)&obj->template_node;
    obj->template_node.next = card_background_bind_dialog_template(obj->entry_table);
    obj->selection_flag = selection_flag;
    card_dev_initialize_background(obj, owner);
    base->update_callback = card_dev_select_background_draw_commands;
    card_dev_select_background_draw_commands(obj);
    return base;
}
