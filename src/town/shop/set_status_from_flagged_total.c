#include "common.h"
#include "engine/script.h"
#include "town/shop.h"
#include "town/system.h"
#include "engine/message/data.h"
#include "engine/message.h"

/* Set script variable 14 to 1 if the selected items have a nonzero total price, otherwise 0. */
void set_status_from_flagged_total(GridMenuObject *grid) {
    if (sum_flagged_entry_prices(grid->entry_base, grid->price_mode) != 0) {
        runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 1;
        return;
    }
    runtime_script_state.script_data.variables[SHOP_RESULT_VARIABLE] = 0;
}
