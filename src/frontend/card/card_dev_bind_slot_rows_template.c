#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Forward the context to func_80047358 with card_dev_slot_rows_template and a fixed argument of 4. */
MenuDisplayNode *card_dev_bind_slot_rows_template(struct CardDevSlotEntry **entries) {
    return func_80047358(entries, &card_dev_slot_rows_template, 4);
}
