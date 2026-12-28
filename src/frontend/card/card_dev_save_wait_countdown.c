#include "common.h"
#include "frontend/card/save_operation.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"

/* Decrement the record's counter and replace its pointer when the counter becomes negative. */
void card_dev_wait_before_slot_load(CardSaveOperationBody *menu) {
    menu->countdown--;
    if (menu->countdown < 0) {
        NODE_HEADER(menu)->update_callback = &card_dev_load_selected_save;
    }
}
