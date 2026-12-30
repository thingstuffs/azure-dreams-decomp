#include "common.h"
#include "engine/audio.h"
#include "engine/movie.h"
#include "ovmovie.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/scene/transition_audio_and_timing.h"

#include "town/scene/resource_request_data.h"
#include "town/data.h"
#include "town/scene/resource.h"

/* Holds the scene music, stops all audio, plays a movie and reloads the town scene and default map resources. */
void play_movie_and_reload_town_files(void) {
    scene_music_hold = SCENE_MUSIC_HOLD;
    SD_Call(AUDIO_STOP_ALL);
    drain_audio_commands_and_service_channels();
    SD_Call(AUDIO_TOWN_MOVIE_START);
    drain_audio_commands_and_service_channels();
    play_movie_with_fixed_display_flag(MOVIE_FILE_JO002, 198);
    SetDispMask(1);
    file_load_com(&town_scene_resource_descriptor);
    file_load_com(&town_map_kind_5_default_resource);
}
