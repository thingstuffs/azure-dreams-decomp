#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"

/* Call close_card_message_and_return_selection with zero when the referenced value is zero. */
void dismiss_card_message_when_result_zero(CardDevDialogDisplay *dialog) {
    if (*dialog->result_slot == 0) {
        close_card_message_and_return_selection(0);
    }
}
