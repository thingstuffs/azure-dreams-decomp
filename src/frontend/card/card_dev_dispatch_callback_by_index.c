#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"

typedef void (*Callback_8001F2F4)(CardSaveOperationBody *menu);

typedef struct CallbackTable_8001F2F4 {
    Callback_8001F2F4 entries[4];
} CallbackTable_8001F2F4;

extern CallbackTable_8001F2F4 card_dev_save_option_callbacks;

/* Invoke the callback selected by the object's callback index. */
void card_dev_dispatch_callback_by_index(CardSaveOperationBody *menu)
{
    CallbackTable_8001F2F4 callbacks;

    callbacks = card_dev_save_option_callbacks;
    callbacks.entries[menu->option_index](menu);
}
