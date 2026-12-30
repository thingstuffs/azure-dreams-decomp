#include "engine/message.h"

#include "engine/graphics.h"
#include "slus/data.h"
#include "engine/object/linked_sprite_display.h"

/* Recompute row count and height for the current mode, store the given mode, clear the pending script and speaker
 * ID and restore the default cue attenuation. */
void reset_script_controller_for_mode(ScriptController *controller, s32 mode) {
    u8 cd_cue_param;

    object_render_cancel_switch = 0;
    set_message_row_count_and_height(controller, mode);
    controller->window_mode = mode;
    controller->reset_requested = 0;
    controller->speaker_id = 0;
    cd_cue_param = cd_cue_defaults_by_target_slot[0];
    controller->field3D = 0;
    controller->pending_script = NULL;
    controller->cd_cue_param = cd_cue_param;
}
