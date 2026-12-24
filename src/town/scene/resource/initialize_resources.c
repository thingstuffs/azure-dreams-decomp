#include "shared/game_work.h"

#include "common.h"
#include "slus.h"
#include "engine/movie.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map/resource.h"
#include "town/scene/resource.h"

#include "town/scene/resource_request_data.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/timed_stream.h"
#include "town/data.h"
/* Initialize town resources and configure the scene. */
void initialize_resources(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    CdReadCommand *resource_data;
    play_movie_with_fixed_display_flag(1, 0x73);
    SetDispMask(1);
    file_load_com(&town_scene_resource_descriptor);
    resource_data = &town_map_kind_5_default_resource;
    file_load_com(resource_data);
    find_or_load_runtime_resource_key(&town_init_runtime_resource_key_a);
    find_or_load_runtime_resource_key(&town_init_runtime_resource_key_b);
    reserve_twch_load(6);
    reserve_twch_load(3);
    town_seq_reserve(0x27, 0x200);
}
