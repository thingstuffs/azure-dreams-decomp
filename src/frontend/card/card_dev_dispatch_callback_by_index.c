#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"

/* Invoke the callback selected by the object's callback index. */
void card_dev_dispatch_callback_by_index(CardSaveOperationBody *menu)
{
    CardSaveOptionTable callbacks;

    callbacks = card_dev_save_option_callbacks;
    callbacks.entries[menu->option_index](menu);
}
