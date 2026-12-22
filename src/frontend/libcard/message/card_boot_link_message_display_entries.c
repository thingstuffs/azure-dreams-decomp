#include "common.h"
#include "engine/texture.h"
#include "frontend/libcard/message.h"
#include "main/data.h"

/* Builds and returns a reverse chain using card_message_chain_indices and limit 7. */
struct ItemMenuPart *card_boot_link_message_display_entries(CardChoiceDisplayNode **entries) {
    return build_reverse_indexed_chain(entries, card_message_chain_indices, 7);
}
