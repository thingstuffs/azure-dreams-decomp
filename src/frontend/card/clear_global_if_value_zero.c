#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"

/* Call process_global with zero when the referenced value is zero. */
void clear_global_if_value_zero(CardDevDialogDisplay *object) {
    if (*object->result_slot == 0) {
        process_global(0);
    }
}
