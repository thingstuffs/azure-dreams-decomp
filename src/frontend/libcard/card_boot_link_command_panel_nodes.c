#include "common.h"
#include "m2c_compat.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Builds a reverse chain using card_panel_chain_indices and limit 0x12. */
struct S_800491F4 *card_boot_link_command_panel_nodes(CardChoiceDisplayNode **input) {
    return build_reverse_indexed_chain(input, card_panel_chain_indices, CARD_COMMAND_ENTRIES);
}
