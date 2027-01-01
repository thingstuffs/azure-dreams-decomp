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

/* Allocates and initializes a node for the supplied data, returning null on failure. */
ObjectNodeHeader *create_catalog_display_node(ObjectNodeHeader *owner) {
    ObjectNodeHeader *node;
    CatalogDisplay *payload;

    node = alloc_flagged_object_node(0);
    if (node != NULL) {
        payload = NODE_BODY(node);
        payload->owner = owner;
        if (init_catalog_display_nodes(payload) != 0) {
            animation_tick_scale = ANIMATION_ONE_FIELD;
            init_catalog_glyph_cache();
            node->sprite = &payload->links;
            init_catalog_state(payload);
            register_node(node, draw_tinted_node_sprites_scratch);
            node->update_callback = &update_catalog;
            SD_Call(AUDIO_CATALOG_OPEN);
        } else {
            release_null_terminated_entries(payload->allocations);
            node->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            node = NULL;
        }
    }
    return node;
}
