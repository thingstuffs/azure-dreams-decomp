#include "engine/message/data.h"
#include "engine/script.h"

void request_script_reset_if_objects_present(void) {
    set_flag_if_list_nonempty(&runtime_script_state);
}
