#include "slus/map_state.h"
#include "shared/movie_list.h"
#include "slus/data.h"
#include "slus/gp_d92c_owned.h"
#include "shared/game_work.h"

#include "engine/movie.h"
#include "town/scene.h"

#include "town/data.h"
/* Appends the scene node to town_movie_callback_list and sets scene_music_hold. */
void append_movie_node_and_hold_music(struct MapRuntimeState *unused_0, void *unused_1)
{
    long enabled;
    append_list_tail(&town_movie_callback_list, &town_movie_music_hold_node);
    enabled = 1;
    scene_music_hold = enabled;
    scene_music_hold = 1;
}
