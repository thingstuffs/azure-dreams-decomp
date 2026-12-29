#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"

/* Run the selected file-management callback for the current slot. */
void card_dev_dispatch_save_option(CardSaveOperationBody *menu)
{
    CardSaveOptionTable callbacks;

    callbacks = card_dev_save_option_callbacks;
    callbacks.entries[menu->option_index](menu);
}
