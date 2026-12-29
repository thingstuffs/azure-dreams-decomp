#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"

/* Runs the callback of the selected save option. */
void card_dev_dispatch_save_option(CardSaveOperationBody *menu)
{
    CardSaveOptionTable callbacks;

    callbacks = card_dev_save_option_callbacks;
    callbacks.entries[menu->option_index](menu);
}
