#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Link the parts of the save heading or the town money panel in reverse table order. */
struct ItemMenuPart *link_save_heading_draw_nodes(struct ItemMenuPart **input) {
    return build_reverse_indexed_chain(input, save_heading_chain_indices, 4);
}
