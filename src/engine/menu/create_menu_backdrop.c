#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "engine/menu.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "slus.h"

/* The statically allocated node: the object node header, then the backdrop body. */
typedef struct MenuBackdropNode {
    ObjectNodeHeader header;
    SevenEntryMenuBackdropBody body;
} MenuBackdropNode;

extern MenuBackdropNode menu_backdrop_node_storage;
extern u8 menu_backdrop_tag[16];

/* Initialize or reset the shared node, link its owner and state, and select its active sub-object. */
ObjectNodeHeader *create_menu_backdrop(struct ObjectNodeHeader *owner, s32 *selection)
{
    ObjectNodeHeader *node = &menu_backdrop_node_storage.header;
    SevenEntryMenuBackdropBody *body = &menu_backdrop_node_storage.body;

    if (find_active_list_node(node) == 0) {
        node = (ObjectNodeHeader *)initialize_scene_object_in_buffer(0, node, 0xCF);
        register_node(node, menu_backdrop_tag);
    } else {
        set_object_cleanup_flag(node);
        node->flags &= 0x7FFF;
        bzero(body, 0x31C);
    }

    upper_draw_context[0].draw.r0 = 0;
    upper_draw_context[0].draw.g0 = 0;
    upper_draw_context[0].draw.b0 = 0;
    upper_draw_context[1].draw.r0 = 0;
    upper_draw_context[1].draw.g0 = 0;
    upper_draw_context[1].draw.b0 = 0;
    initialize_menu_backdrop_display_nodes(body, 7);

    node->sprite = (SpriteFrameState *)body->template_anchor;
    body->display_node_chain = link_menu_backdrop_display_nodes(&body->node_pointers[0]);
    body->selection = selection;
    initialize_menu_backdrop_layout(body, owner);
    node->update_callback = update_menu_backdrop_variant;
    update_menu_backdrop_variant(body);
    return node;
}
