#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Link the slot details in reverse table order, stopping at the first index of 21 or greater. */
struct ItemMenuPart *card_boot_link_slot_details_entries(struct CardChoiceDisplayNode **entries) {
    return build_reverse_indexed_chain(entries, &card_boot_slot_details_chain_indices, 0x15);
}
