#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Calls build_reverse_indexed_chain_80047358 with the supplied context, card_dev_slot_window_template, and 10. */
MenuDisplayNode *card_dev_bind_slot_window_template(CardDevMenuEntry **entries) {
    return build_reverse_indexed_chain_80047358(entries, &card_dev_slot_window_template, 0xa);
}
