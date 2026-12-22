#include "engine/window.h"
#include "engine/window/params.h"
#include "common.h"

#include "slus/data.h"

/* Passes the fixed runtime data pair and supplied value to create_window_object. */
void create_default_window_object(struct ScriptController *script_controller) {
    create_window_object(default_window_node_storage, &default_window_model_storage, script_controller);
}
