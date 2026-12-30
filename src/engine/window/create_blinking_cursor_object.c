#include "engine/window/choice_info.h"
#include "engine/window/cursor_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"

#include "engine/window/model.h"
#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"
#include "engine/graphics.h"
#include "slus/blinking_cursor_data.h"
#include "slus/window_node_list_data.h"

/* Creates a window's blinking cursor, prepares its three textures and links it to the script controller. */
void create_blinking_cursor_object(struct ObjectNodeHeader *node_addr, WindowModel *model, WindowOverlayBody *overlay,
                                   s16 child_index, s32 variant_offset, struct ScriptController *owner) {
    WindowCursorBody *cursor;
    SpriteFrameState *display;
    ObjectNodeHeader *node;

    node = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, node_addr, SCENE_NODE_WORDS,
                                     &window_node_list_storage.task.header.next);
    node->update_callback = &update_blinking_cursor_with_bright_idle;
    register_node(node, &draw_linked_sprite_nodes);
    cursor = NODE_BODY(node);
    display = node->sprite;
    cursor->head.parent = &overlay->head;
    cursor->head.active = 1;
    cursor->head.index = child_index;
    init_unit_scale_record(model, overlay->head.draw.render.model);
    cursor->head.draw.render.model = model;
    model->ordering_depth = 6;
    cursor->head.draw.render.model->offset.vx = 71;
    cursor->head.draw.render.model->offset.vy = 2;
    cursor->head.draw.render.image = NULL;
    cursor->head.draw.render.draw_callback = NULL;
    prepend_embedded_object_node(owner, &cursor->head);
    display->color.word = COLOR_BRIGHT_GRAY;
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_0,
                                              &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_1,
                                              &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, &blinking_cursor_texture_template_2,
                                              &blinking_cursor_texture_descriptor_2.part);
    display->source = &blinking_cursor_texture_descriptor_1.part;
    display->frame_entry = NULL;
    display->frame_index = 0;
    display->frame_ticks = 0;
    display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    cursor->variant_offset = variant_offset;
}
