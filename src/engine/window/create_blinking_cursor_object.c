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

/* Initializes and links a runtime node, then sets its record, state, and display data. */
void create_blinking_cursor_object(struct ObjectNodeHeader *node_addr, WindowModel *model, WindowOverlayBody *overlay, s16 initial_mode, s32 initial_value,
    struct ScriptController *owner) {
    WindowCursorBody *state;
    SpriteFrameState *display;
    ObjectNodeHeader *node;

    node = initialize_runtime_node_storage(0x11, node_addr, 0x49, &window_node_list_storage);
    node->update_callback = &update_blinking_cursor_with_bright_idle;
    register_node(node, &draw_linked_sprite_nodes);
    state = NODE_BODY(node);
    display = node->sprite;
    state->overlay = overlay;
    state->enabled = 1;
    state->cursor_offset = initial_mode;
    init_unit_scale_record(model, overlay->draw.render.model);
    state->render.model = model;
    model->ordering_depth = 6;
    state->render.model->offset_x = 0x47;
    state->render.model->offset_y = 2;
    state->render.image = 0;
    state->render.draw_callback = 0;
    prepend_embedded_object_node(owner, state);
    display->color.word = 0xC0C0C0;
    copy_texture_descriptor_with_page_offsets(&state->overlay->draw.textured, &blinking_cursor_texture_template_0, &blinking_cursor_texture_descriptor_0.part);
    copy_texture_descriptor_with_page_offsets(&state->overlay->draw.textured, &blinking_cursor_texture_template_1, &blinking_cursor_texture_descriptor_1.part);
    copy_texture_descriptor_with_page_offsets(&state->overlay->draw.textured, &blinking_cursor_texture_template_2, &blinking_cursor_texture_descriptor_2.part);
    display->source = &blinking_cursor_texture_descriptor_1.part;
    display->frame_entry = 0;
    display->frame_index = 0;
    display->frame_ticks = 0;
    display->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    state->variant_offset = initial_value;
}
