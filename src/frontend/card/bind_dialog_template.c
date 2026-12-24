#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Forwards the target with fixed data D_80408C84 and value 6. */
MenuDisplayNode *bind_dialog_template(CardChoiceDisplayNode **entries) {
    return build_reverse_indexed_chain_80047358(entries, &card_dialog_template, 6);
}
