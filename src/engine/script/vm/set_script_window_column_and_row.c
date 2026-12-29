#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/script/vm.h"

void set_script_window_column_and_row(s16 column, s16 row) {
    runtime_script_state.window.column = column;
    runtime_script_state.window.row = row;
}
