#include "engine/message.h"
#include "engine/object.h"
#include "engine/script/vm.h"

/* Return whether the window handler differs from the idle callback installed by the end-message opcode. */
s32 has_active_script_handler(ScriptController *controller) {
    return controller->window.message_handler != noop_runtime_record_idle;
}
