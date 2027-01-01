#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"

/* Takes the card message away when the watched result becomes 0. */
void dismiss_card_message_when_result_zero(CardDevDialogDisplay *dialog) {
    if (*dialog->result_slot == CARD_WAIT_RELEASE) {
        close_card_message_and_return_selection(0);
    }
}
