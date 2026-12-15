#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* Pass the caller's context and fixed data to func_80047358. */
MenuDisplayNode *card_dev_bind_panel_template(CardMenuDisplayNode **entries) {
    return func_80047358(entries, &card_dev_command_panel_template, CARD_OPTION_ENTRIES);
}
