#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Links the command panel's entries into a chain, in the reverse of the order of card_panel_chain_indices, and
 * returns its head. */
struct ItemMenuPart *card_boot_link_command_panel_nodes(CardChoiceDisplayNode **entries) {
    return build_reverse_indexed_chain(entries, card_panel_chain_indices, CARD_COMMAND_ENTRIES);
}
