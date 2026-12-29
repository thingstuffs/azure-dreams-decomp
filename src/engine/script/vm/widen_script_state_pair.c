#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script/vm.h"

/* Store the signed text column and row in the first two script variables. */
void copy_window_position_to_script_vars(void) {
    ScriptController *controller = &runtime_script_state;
    s32 column = controller->window.column;
    s32 row = controller->window.row;

    controller->script_data.variables[0] = column;
    controller->script_data.variables[1] = row;
}
