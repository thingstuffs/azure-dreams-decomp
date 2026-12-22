#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Builds and returns a reverse chain of paired choice nodes using card_choice_chain_indices and limit 4. */
struct ItemMenuPart *card_boot_link_choice_panel_nodes(CardChoiceDisplayNode **nodes) {
    return build_reverse_indexed_chain(nodes, card_choice_chain_indices, 4);
}
