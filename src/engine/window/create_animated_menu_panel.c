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
                                                  s16 target_y, s16 width, s32 panel_flags, const char *label_text) {
    AnimatedMenuPanelNode *entity;
    AnimatedMenuPanelBody *panel;
    Template96 *buffer_addr;
    void *display_link;

    entity = (AnimatedMenuPanelNode *)alloc_flagged_object_node(0);
    if (entity != NULL) {
        panel = &entity->body;
        buffer_addr = alloc_node_body(0);
        panel->template_buffer = buffer_addr;
        if (buffer_addr != NULL) {
            panel->flags = panel_flags;
            panel->target_x = target_x - 160;
            panel->target_y = target_y - 128;
            init_menu_panel(panel, style_flags, label_text, start_x,
                            start_y,
                            width);
            display_link = &panel->elements[0].link;
            entity->header.sprite = display_link;
            register_node(&entity->header, draw_tinted_node_sprites_scratch);
            entity->header.update_callback = ease_panel_toward_target;
        } else {
            entity->header.flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            entity = NULL;
        }
    }
    return entity;
}
