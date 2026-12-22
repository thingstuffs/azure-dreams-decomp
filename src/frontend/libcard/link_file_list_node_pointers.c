#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Calls build_reverse_indexed_chain for the target with fixed data and a value of 0x15. */
struct ItemMenuPart *link_file_list_node_pointers(struct CardFileListEntry **target) {
    return build_reverse_indexed_chain(target, &card_file_list_chain_indices, 0x15);
}
