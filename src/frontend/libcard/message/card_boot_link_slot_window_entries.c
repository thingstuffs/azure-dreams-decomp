#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard/message.h"
#include "main/data.h"

/* Builds a reverse chain using card_slot_chain_indices and limit 10. */
struct ItemMenuPart *card_boot_link_slot_window_entries(CardChoiceDisplayNode **entries) {
    return build_reverse_indexed_chain(entries, card_slot_chain_indices, 0xa);
}
