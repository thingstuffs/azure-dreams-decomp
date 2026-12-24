#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* Calls build_reverse_indexed_chain for the target with fixed data and a value of 0x15. */
struct ItemMenuPart *card_boot_link_slot_details_entries(struct CardBootSlotDetailsEntry **entries) {
    return build_reverse_indexed_chain(entries, &card_boot_slot_details_chain_indices, 0x15);
}
