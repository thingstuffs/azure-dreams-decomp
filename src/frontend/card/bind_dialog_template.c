#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Links the six entries of a dialog as card_dialog_template orders them and returns the chain. */
MenuDisplayNode *bind_dialog_template(CardChoiceDisplayNode **entries) {
    return card_server_build_reverse_indexed_chain(entries, &card_dialog_template, 6);
}
