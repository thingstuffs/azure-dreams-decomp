#include "shared/game_work.h"

#include "common.h"
#include "slus.h"
#include "engine/movie.h"
#include "ovmovie.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map/resource.h"
#include "town/scene/resource.h"

#include "town/scene/resource_request_data.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/timed_stream.h"
#include "town/data.h"
/* Play JO001, enable the display and load town resources. Reserve characters 6 and 3 and request sequence 0 from
 * stream 0x27. */
void play_movie_and_load_town(void)
{
    CdReadCommand *resource_descriptor;
    play_movie_with_fixed_display_flag(MOVIE_FILE_JO001, 115);
    SetDispMask(1);
    file_load_com(&town_scene_resource_descriptor);
    resource_descriptor = &town_map_kind_5_default_resource;
    file_load_com(resource_descriptor);
    find_or_load_runtime_resource_key(&town_init_runtime_resource_key_a);
    find_or_load_runtime_resource_key(&town_init_runtime_resource_key_b);
    reserve_twch_load(6);
    reserve_twch_load(3);
    town_seq_reserve(TOWN_STREAM_STARTUP, AUDIO_PLAY_SEQUENCE);
}
