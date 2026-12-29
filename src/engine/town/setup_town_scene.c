#include "common.h"

#include "engine/audio.h"
#include "engine/graphics.h"
#include "engine/movie.h"
#include "engine/scene.h"
#include "engine/town.h"
#include "sdk/libetc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "slus/data.h"

#include "town/player/initialize_scene_for_mode.h"
#include "town/scene/resource.h"
#include "town/scene/resource_request_data.h"
#include "dungeon/actor.h"
#include "ovmovie.h"

/* Synchronize rendering, enable display output, and run runtime setup. */
void setup_town_scene(void) {
    VSync(VSYNC_WAIT_NEXT);
    VSync(VSYNC_WAIT_NEXT);
    DrawSync(GPU_SYNC_WAIT);
    SD_Call(AUDIO_STOP_ALL);
    drain_audio_commands_and_service_channels();
    VSync(VSYNC_WAIT_NEXT);
    town_movie_exe(MOVIE_FILE_LOP1, 1499);
    SetDispMask(1);
    file_load_com(&town_scene_resource);
    file_load_com(&town_scene_resource_descriptor);
    file_load_com(&town_map_kind_5_default_resource);
    file_load_com(&town_map_shared_second_resource);
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
    find_or_load_runtime_resource_key(&town_scene_setup_resource);
    reserve_twch_load(1);
    reserve_tw_mon_load(TOWN_LOAD_BASE);
    plt_init_sleep_set();
}
