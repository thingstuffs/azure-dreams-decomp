#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* Pass the caller's context and fixed data to build_reverse_indexed_chain_80047358. */
MenuDisplayNode *card_dev_bind_panel_template(CardMenuDisplayNode **entries) {
    return build_reverse_indexed_chain_80047358(entries, card_dev_command_panel_template, CARD_OPTION_ENTRIES);
}
