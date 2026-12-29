#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"

void invoke_scene_method_event_11(void) {
    town_scene_root->services->tw_sd_sq_ld_call(TOWN_STREAM_INDOORS, AUDIO_PLAY_SEQUENCE);
}
