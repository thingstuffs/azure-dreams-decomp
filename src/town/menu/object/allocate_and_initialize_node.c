#include "shared/object_node.h"
#include "engine/node/registration.h"
#include "engine/graphics.h"
#include "common.h"
#include "shared/object_flags.h"
#include "town/menu/catalog.h"
#include "engine/item.h"
#include "town/menu.h"
#include "town/menu/state.h"
#include "slus.h"
#include "slus/animation_tick_data.h"

extern s32 D_80126704;

/* Allocates and initializes a node for the supplied data, returning null on failure. */
static ObjectNodeHeader *create_catalog_display_node(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node;
    CatalogDisplay *payload;

    node = allocate_flagged_object_node(0);
    if (node != 0) {
        payload = NODE_BODY(node);
        payload->owner = owner;
        if (initialize_catalog_display_nodes(payload) != 0) {
            animation_tick_scale = 1;
            initialize_catalog_glyph_cache();
            node->sprite = (u8 *)node + 0x68;
            initialize_catalog_state(payload);
            register_node(node, draw_tinted_node_sprites_scratch);
            node->update_callback = &D_80126704;
            SD_Call(0x701);
        } else {
            release_null_terminated_entries(payload->allocations);
            node->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            node = 0;
        }
    }
    return node;
}
