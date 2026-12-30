#include "engine/window/choice_info.h"
#include "engine/window/cursor_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/window_choice_data.h"

#include "engine/window/model.h"
#include "engine/node.h"
#include "engine/object.h"
#include "engine/window.h"
#include "shared/entity.h"
#include "slus/data.h"
#include "slus/window_node_list_data.h"

/* Initializes a sprite node, links it to its owner, and applies its initial display state. */
void init_cursor_sprite_object(MenuChoiceCursorStorage *storage, WindowModel *transform, WindowOverlayBody *overlay,
                               s16 child_index, s32 variant_offset, struct ScriptController *owner) {
    ObjectPosition *position;
    WindowCursorBody *cursor;
    SpriteFrameState *sprite;
    ObjectNodeHeader *node;

    node = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, &storage->node, SCENE_NODE_WORDS,
                                     &window_node_list_storage.task.header.next);
    node->update_callback = update_cursor_blink_colors;
    register_node(node, &draw_linked_sprite_nodes);
    cursor = NODE_BODY(node);
    position = node->position;
    sprite = node->sprite;
    cursor->head.parent = &overlay->head;
    cursor->head.active = 1;
    cursor->head.index = child_index;
    init_unit_scale_record(transform, overlay->head.draw.render.model);
    cursor->head.draw.render.model = transform;
    transform->ordering_depth = 6;
    cursor->head.draw.render.model->offset.vx = 71;
    cursor->head.draw.render.model->offset.vy = 2;
    cursor->head.draw.render.image = NULL;
    cursor->head.draw.render.draw_callback = NULL;
    prepend_embedded_object_node(owner, &cursor->head);
    sprite->color.word = COLOR_BRIGHT_GRAY;
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_0,
                                              cursor_texture_descriptor_0);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_1,
                                              cursor_texture_descriptor_1);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_2,
                                              cursor_texture_descriptor_2);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_3,
                                              cursor_texture_descriptor_3);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_4,
                                              cursor_texture_descriptor_4);
    copy_texture_descriptor_with_page_offsets(&cursor->head.parent->draw.textured, cursor_texture_template_5,
                                              cursor_texture_descriptor_5);
    sprite->source = cursor_texture_descriptor_1;
    sprite->frame_entry = NULL;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    cursor->variant_offset = variant_offset;
    update_cursor_blink_colors(cursor, position, sprite);
}
