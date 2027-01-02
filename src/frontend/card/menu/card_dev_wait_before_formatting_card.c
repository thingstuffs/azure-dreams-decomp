#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/menu.h"
#include "main/data.h"

/* Decrement the record's counter and replace its pointer when the counter becomes negative. */
void card_dev_wait_before_formatting_card(CardChooserBody *chooser) {
    chooser->format_countdown--;
    if (chooser->format_countdown < 0) {
        NODE_HEADER(chooser)->update_callback = card_dev_format_card_with_retry;
    }
}
