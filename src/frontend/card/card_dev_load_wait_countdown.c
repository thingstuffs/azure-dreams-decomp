#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/load.h"

/* Decrement the record counter and replace its pointer when the counter becomes negative. */
void card_dev_wait_before_save_write(CardDevSaveDestinationScreen *screen) {
    screen->countdown--;
    if (screen->countdown < 0) {
        NODE_HEADER(screen)->update_callback = card_dev_write_selected_save;
    }
}
