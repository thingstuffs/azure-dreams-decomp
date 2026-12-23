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
extern u32 town_map_kind_5_default_resource[2];

/* Synchronize rendering, enable display output, and run runtime setup. */
void setup_town_scene(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    VSync(0);
    VSync(0);
    DrawSync(0);
    SD_Call(0x7F);
    drain_audio_commands_and_service_channels();
    VSync(0);
    town_movie_exe(0x16, 0x5DB);
    SetDispMask(1);
    file_load_com(&town_scene_resource);
    file_load_com(town_scene_resource_descriptor);
    file_load_com(town_map_kind_5_default_resource);
    file_load_com(town_map_shared_second_resource);
    load_town_sprite_bundle_and_clear_alternates();
    init_town_runtime_objects();
    find_or_load_runtime_resource_key(&town_scene_setup_resource);
    reserve_twch_load(1);
    reserve_tw_mon_load(1);
    plt_init_sleep_set();
}
