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
void init_cursor_sprite_object(MenuChoiceCursorStorage *storage, WindowModel *transform, WindowOverlayBody *overlay, s16 cursor_offset, s32 sprite_base,
    struct ScriptController *owner) {
    ObjectPosition *render_data;
    WindowCursorBody *state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *node;

    node = initialize_runtime_node_storage(0x11, &storage->node, 0x49, &window_node_list_storage.task.header.next);
    node->update_callback = update_cursor_blink_colors;
    register_node(node, &draw_linked_sprite_nodes);
    state = NODE_BODY(node);
    render_data = node->position;
    sprite = node->sprite;
    state->head.parent = &overlay->head;
    state->head.active = 1;
    state->head.index = cursor_offset;
    init_unit_scale_record(transform, overlay->head.draw.render.model);
    state->head.draw.render.model = transform;
    transform->ordering_depth = 6;
    state->head.draw.render.model->offset.vx = 0x47;
    state->head.draw.render.model->offset.vy = 2;
    state->head.draw.render.image = 0;
    state->head.draw.render.draw_callback = 0;
    prepend_embedded_object_node(owner, &state->head);
    sprite->color.word = 0xC0C0C0;
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_0, cursor_texture_descriptor_0);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_1, cursor_texture_descriptor_1);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_2, cursor_texture_descriptor_2);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_3, cursor_texture_descriptor_3);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_4, cursor_texture_descriptor_4);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, cursor_texture_template_5, cursor_texture_descriptor_5);
    sprite->source = cursor_texture_descriptor_1;
    sprite->frame_entry = 0;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    state->variant_offset = sprite_base;
    update_cursor_blink_colors(state, render_data, sprite);
}
