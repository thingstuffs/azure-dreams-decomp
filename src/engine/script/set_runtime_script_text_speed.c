#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/script.h"

void set_runtime_script_text_speed(s32 text_speed) {
    set_script_controller_text_speed(&runtime_script_state, text_speed);
}
