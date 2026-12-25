#include "common.h"
#include "engine/audio.h"
#include "engine/movie.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/gp_d92c_owned.h"
#include "town/scene/flags.h"

#include "town/scene/resource_request_data.h"
#include "town/data.h"

/* Sets the global flag, runs the setup sequence, and processes both global data blocks. */
void play_movie_and_reload_town_files(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    scene_music_hold = 1;
    SD_Call(AUDIO_STOP_ALL);
    drain_audio_commands_and_service_channels();
    SD_Call(0x60C);
    drain_audio_commands_and_service_channels();
    play_movie_with_fixed_display_flag(0x13, 0xC6);
    SetDispMask(1);
    file_load_com(&town_scene_resource_descriptor);
    file_load_com(&town_map_kind_5_default_resource);
}
