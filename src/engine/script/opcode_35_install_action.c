#include "common.h"

#include "engine/script.h"
#include "engine/script/vm.h"

/* Opcode 0x23: Park the script (installs an idle message handler). */
void script_park(MessageWindow *window) {
    window->message_handler = (MessageWindowHandler)noop_installed_script_action;
}
