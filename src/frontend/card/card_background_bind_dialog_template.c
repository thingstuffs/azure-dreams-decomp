#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Forwards the context with card_background_dialog_template and the fixed value 7. */
MenuDisplayNode *card_background_bind_dialog_template(struct CardDevMenuEntry **entries) {
    return card_server_build_reverse_indexed_chain(entries, &card_background_dialog_template, 7);
}
