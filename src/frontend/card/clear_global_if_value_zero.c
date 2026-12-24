#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"

/* Call refresh_card_message_object with zero when the referenced value is zero. */
void clear_global_if_value_zero(CardDevDialogDisplay *dialog) {
    if (*dialog->result_slot == 0) {
        refresh_card_message_object(0);
    }
}
