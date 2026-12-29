#include "common.h"

#include "engine/message.h"
#include "engine/message/data.h"

/* Disable skipping in the runtime message window for a nonzero argument and enable it for zero. */
void mes_skip_disable_set(s8 skip_disabled) {
    runtime_script_state.window.skip_disabled = skip_disabled;
}
