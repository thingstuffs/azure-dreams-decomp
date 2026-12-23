#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Forwards the context with card_background_dialog_template and the fixed value 7. */
MenuDisplayNode *card_background_bind_dialog_template(struct CardDevMenuEntry **entries) {
    return build_reverse_indexed_chain_80047358(entries, &card_background_dialog_template, 7);
}
