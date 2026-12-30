#include "engine/graphics.h"
#include "engine/message.h"

void clear_script_controller_requests(ScriptController *controller) {
    controller->reset_requested = 0;
    controller->speaker_id = 0;
    controller->pending_script = NULL;
}
