#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* Return the chain built from the 18 command panel entries and their template. */
MenuDisplayNode *card_dev_bind_panel_template(CardMenuDisplayNode **entries) {
    return card_server_build_reverse_indexed_chain(entries, card_dev_command_panel_template, CARD_OPTION_ENTRIES);
}
