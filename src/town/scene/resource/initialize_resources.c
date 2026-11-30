#include "shared/game_work.h"

#include "common.h"
#include "slus.h"
#include "engine/movie.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map/resource.h"
#include "town/scene/resource.h"

extern u32 town_scene_resource_descriptor[2];
extern u32 D_800D1D54[2];
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/timed_stream.h"
/* Initialize town resources and configure the scene. */
void initialize_resources(void)
{
    void *resource_data;
    play_movie_with_fixed_display_flag(1, 0x73);
    SetDispMask(1);
    file_load_com(&town_scene_resource_descriptor);
    resource_data = D_800D1D54;
    file_load_com(resource_data);
    find_or_load_runtime_resource_key(&D_80080F48);
    find_or_load_runtime_resource_key(&D_80080F98);
    reserve_twch_load(6);
    reserve_twch_load(3);
    town_seq_reserve(0x27, 0x200);
}
