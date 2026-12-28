#include "engine/menu/animated_panel.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"

#include "engine/node.h"
#include "engine/window.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Allocate and initialize an entity with a resource buffer and position targets. */
AnimatedMenuPanelNode *create_animated_menu_panel(s32 style_flags, s16 start_x, s16 start_y, s16 target_x,
                                 s16 target_y, s16 width, s32 flags, const char *label_text) {
    AnimatedMenuPanelNode *entity;
    AnimatedMenuPanelBody *state;
    Template96 *buffer_addr;
    void *display_link;

    entity = (AnimatedMenuPanelNode *)allocate_flagged_object_node(0);
    if (entity != 0) {
        state = &entity->body;
        buffer_addr = allocate_node_body(0);
        state->template_buffer = buffer_addr;
        if (buffer_addr != 0) {
            state->flags = flags;
            state->target_x = target_x - 0xA0;
            state->target_y = target_y - 0x80;
            init_menu_panel(state, style_flags, label_text, start_x,
                          start_y,
                          width);
            display_link = &state->elements[0].link;
            entity->header.sprite = display_link;
            register_node(entity, draw_tinted_node_sprites_scratch);
            entity->header.update_callback = ease_panel_toward_target;
        } else {
            entity->header.flags |= NODE_REMOVE;
            D_800814A0_abs |= OBJECT_REMOVE_PENDING;
            entity = 0;
        }
    }
    return entity;
}
