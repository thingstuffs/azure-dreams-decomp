#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/menu.h"
#include "main/data.h"

/* Decrement the record's counter and replace its pointer when the counter becomes negative. */
void decrement_card_menu_countdown(CardChooserBody *chooser) {
    chooser->format_countdown--;
    if (chooser->format_countdown < 0) {
        NODE_HEADER(chooser)->update_callback = card_boot_format_card_and_show_result;
    }
}
