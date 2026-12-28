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
void create_blinking_cursor_object(struct ObjectNodeHeader *node_addr, WindowModel *model, WindowOverlayBody *overlay, s16 initial_mode, s32 initial_value,
    struct ScriptController *owner) {
    WindowCursorBody *state;
    SpriteFrameState *display;
    ObjectNodeHeader *node;

    node = initialize_runtime_node_storage(0x11, node_addr, 0x49, &window_node_list_storage.task.header.next);
    node->update_callback = &update_blinking_cursor_with_bright_idle;
    register_node(node, &draw_linked_sprite_nodes);
    state = NODE_BODY(node);
    display = node->sprite;
    state->head.parent = &overlay->head;
    state->head.active = 1;
    state->head.index = initial_mode;
    init_unit_scale_record(model, overlay->head.draw.render.model);
    state->head.draw.render.model = model;
    model->ordering_depth = 6;
    state->head.draw.render.model->offset.vx = 0x47;
    state->head.draw.render.model->offset.vy = 2;
    state->head.draw.render.image = 0;
    state->head.draw.render.draw_callback = 0;
    prepend_embedded_object_node(owner, &state->head);
    display->color.word = 0xC0C0C0;
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, &blinking_cursor_texture_template_0, &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, &blinking_cursor_texture_template_1, &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&state->head.parent->draw.textured, &blinking_cursor_texture_template_2, &blinking_cursor_texture_descriptor_2.part);
    display->source = &blinking_cursor_texture_descriptor_1.part;
    display->frame_entry = 0;
    display->frame_index = 0;
    display->frame_ticks = 0;
    display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    state->variant_offset = initial_value;
}
