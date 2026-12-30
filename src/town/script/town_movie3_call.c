#include "common.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "engine/movie.h"
#include "ovmovie.h"
#include "engine/scene.h"
#include "town/scene.h"
#include "town/scene/resource_request_data.h"

/* Clear scene_music_hold, play JO003 and reload the town scene resources. */
void town_movie3_call(void) {
    scene_music_hold = SCENE_MUSIC_FREE;
    play_movie_with_fixed_display_flag(MOVIE_FILE_JO003, 772);
    file_load_com(&town_scene_resource_descriptor);
}
