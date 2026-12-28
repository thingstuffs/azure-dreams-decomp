#include "common.h"
#include "slus/gp_d92c_owned.h"
#include "engine/movie.h"
#include "ovmovie.h"
#include "engine/scene.h"
#include "town/scene.h"
#include "town/scene/resource_request_data.h"

/* town_movie3_call: Clear the shared flag and invoke the movie setup routines. */
void town_movie3_call(void) {
    scene_music_hold = 0;
    play_movie_with_fixed_display_flag(MOVIE_FILE_JO003, 772);
    file_load_com(&town_scene_resource_descriptor);
}
