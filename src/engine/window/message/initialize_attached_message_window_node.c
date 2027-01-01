#include "engine/window/attached_message_window.h"
#include "engine/object/render_words.h"
#include "slus/window_node_list_data.h"

#include "common.h"
#include "engine/object.h"

WindowPoint attached_window_default_page = { 0x3E0, 0x1DE };
WindowSize attached_window_default_texture_size = { 48, 16 };

/* Registers an attached message-window node with fade, drawing and update callbacks and variant data. */
void init_attached_message_window_node(ObjectNodeHeader *node_storage, WindowModel *model, WindowObjectBody *parent,
                                       s16 object_id, ScriptController *owner) {
    s32 color;
    ObjectNodeHeader *node;
    AttachedMessageWindowBody *window;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    node = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, node_storage, SCENE_NODE_WORDS,
                                     &window_node_list_storage.task.header.next);
    node->update_callback = dispatch_window_fade_and_update_extents;
    register_node(node, draw_linked_sprite_nodes);

    window = NODE_BODY(node);
    position = node->position;
    sprite = node->sprite;
    window->head.parent = &parent->head;
    window->head.active = 1;
    window->head.index = object_id;

    init_unit_scale_record(model, parent->head.draw.render.model);

    window->head.draw.render.model = model;
    window->head.draw.render.image = NULL;
    window->head.draw.render.draw_callback = draw_window_rects;
    copy_window_params(&window->head.draw, &attached_node_default_parameters);
    prepend_embedded_object_node(owner, &window->head);

    color = COLOR_NEUTRAL;
    window->head.draw.textured.page = attached_window_default_page;
    window->handler = install_speaker_name_plate_handler;
    window->head.draw.textured.texture_size = attached_window_default_texture_size;
    position->x.w.i = 0;
    sprite->color.word = color;
    sprite->source = attached_node_default_render_data;
    sprite->frame_entry = NULL;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    window->owner = owner;
    window->speaker_id = owner->speaker_id;
    window->head.draw.render.model->translation.vy =
        attached_window_y_translations[window->owner->window_mode];
}
