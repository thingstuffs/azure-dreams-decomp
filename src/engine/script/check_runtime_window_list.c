#include "engine/message/data.h"
#include "engine/script.h"

void check_runtime_window_list(void) {
    is_list_nonempty(&runtime_script_state);
}
