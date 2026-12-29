#include "common.h"
#include "town/menu/catalog.h"
#include "shared/item_menu.h"
#include "town/menu/catalog_parts.h"
#include "engine/graphics.h"
#include "town/menu.h"



#include "town/data.h"



/* Initializes 98 linked nodes and attaches their table to the context. */
s32 initialize_catalog_display_nodes(CatalogDisplay *display) {
    ItemMenuPart **node_slots;
    ItemMenuPart *nodes;
    ItemMenuPartPosition *positions;
    ItemMenuDisplayPosition *vectors;
    ItemMenuPart *prev_node;
    s32 node_index;

    prev_node = NULL;
    node_index = 0;
    node_slots = catalog_display_node_slots;
    vectors = catalog_display_part_vectors;
    positions = catalog_display_part_positions;
    nodes = catalog_display_parts;
    for (; node_index < CATALOG_PART_COUNT; node_index++) {
        node_slots[node_index] = &nodes[node_index];
        nodes[node_index].position = &positions[node_index];
        node_slots[node_index]->vector = &vectors[node_index];
        node_slots[node_index]->next = prev_node;
        prev_node = node_slots[node_index];
    }
    apply_display_block_defaults(catalog_display_node_slots, CATALOG_PART_COUNT);
    apply_display_vector_defaults(catalog_display_node_slots, CATALOG_PART_COUNT);
    display->parts = catalog_display_node_slots;
    display->links.next = catalog_display_node_slots[CATALOG_CURSOR_PART];
    return 1;
}

