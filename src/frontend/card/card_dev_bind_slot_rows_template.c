#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Forward the context to card_server_build_reverse_indexed_chain with card_dev_slot_rows_template and a fixed argument of 4. */
MenuDisplayNode *card_dev_bind_slot_rows_template(struct CardDevMenuEntry **entries) {
    return card_server_build_reverse_indexed_chain(entries, &card_dev_slot_rows_template, 4);
}
