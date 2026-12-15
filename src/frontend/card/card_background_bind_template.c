#include "common.h"
#include "frontend/card/slot_marker.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Calls func_80047358 with the supplied context, card_dev_slot_window_template, and 10. */
MenuDisplayNode *card_background_bind_template(CardDevMenuEntry **entries) {
    return func_80047358(entries, &card_dev_slot_window_template, 0xa);
}
