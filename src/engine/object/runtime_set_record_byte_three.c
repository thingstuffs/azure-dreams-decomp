#include "engine/object.h"
#include "engine/message.h"

/* init_message_window copies this default into the new window's text speed. */
void set_script_controller_text_speed(ScriptController *controller, s32 text_speed) {
    controller->text_speed = text_speed;
}
