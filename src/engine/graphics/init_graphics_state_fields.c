#include "engine/message.h"

#include "engine/graphics.h"
#include "slus/data.h"
#include "slus/gp_shared_8099c.h"

/* Sets up the script controller for a mode: text row scale, no pending script or speaker, and the default CD cue. */
void reset_script_controller_for_mode(ScriptController *controller, s32 mode)
{
    u8 cd_cue_param;

    object_render_cancel_switch = 0;
    set_message_row_count_and_height(controller, mode);
    controller->window_mode = mode;
    controller->reset_requested = 0;
    controller->speaker_id = 0;
    cd_cue_param = cd_cue_defaults_by_target_slot[0];
    controller->field3D = 0;
    controller->pending_script = 0;
    controller->cd_cue_param = cd_cue_param;
}
