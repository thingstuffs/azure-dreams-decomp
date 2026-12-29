#include "common.h"
#include "frontend/card/load.h"
#include "main/data.h"
#include "shared/object_node.h"

#include "frontend/card/server_aliases.h"

/* Returns to menu selection input when the dialog answer is nonzero; otherwise calls card_dev_enter_saving_progress. */
void card_dev_handle_save_confirm_answer(CardDevSaveDestinationScreen *screen) {
    if (screen->dialog_answer != 0) {
        NODE_HEADER(screen)->update_callback = handle_menu_selection_input;
        return;
    } else {
        card_dev_enter_saving_progress(screen);
    }
}
