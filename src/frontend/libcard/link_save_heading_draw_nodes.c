#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"


/* Builds a reverse chain of save-heading nodes using save_heading_chain_indices and limit 4. */
struct ItemMenuPart *link_save_heading_draw_nodes(struct ItemMenuPart **input) {
    return build_reverse_indexed_chain(input, save_heading_chain_indices, 4);
}
