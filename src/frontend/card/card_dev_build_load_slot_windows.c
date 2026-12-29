#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/server_aliases.h"

/* Build one of five save destination windows per call, including empty slots. On a header read failure, show a
 * notice and switch callbacks. After the fifth window, the next call installs the highlight handler. */
void card_dev_build_save_destination_windows(CardDevSaveDestinationScreen *screen)
{
    s32 index;

    index = screen->window_count;
    if (index < CARD_SLOT_COUNT) {
        if (card_dev_load_slot_metadata(index) != 0) {
            ObjectNodeHeader *object = NODE_HEADER(screen);

            screen->windows[index] = init_card_window_slot_object(object, index);
            screen->window_count++;
        } else {
            screen->state_callback = card_dev_update_save_destination_highlight;
            card_dev_show_load_failure_notice(NODE_HEADER(screen));
            NODE_HEADER(screen)->update_callback = install_pending_load_completion_callback;
        }
    }
    if (index == CARD_SLOT_COUNT) {
        NODE_HEADER(screen)->update_callback = card_dev_update_save_destination_highlight;
    }
}
