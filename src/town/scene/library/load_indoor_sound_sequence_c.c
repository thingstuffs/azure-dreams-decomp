#include "common.h"
#include "town/scene/record_services.h"
#include "shared/record_ptrs.h"
#include "town.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"
void load_indoor_sound_sequence_c(void) {
    TownResourceContext *scene_root;
    scene_root = town_scene_root;
    scene_root->services->tw_sd_sq_ld_call(TOWN_STREAM_INDOORS, AUDIO_PLAY_SEQUENCE);
}
