#include "shared/movie_list.h"
#include "slus/data.h"
#include "slus/gp_d92c_owned.h"
#include "shared/game_work.h"

#include "engine/movie.h"
#include "town/scene.h"

extern MovieListNode town_movie_music_hold_node;
/* Appends the scene node to town_movie_callback_list and sets scene_music_hold. */
void append_movie_node_and_hold_music(void)
{
    long enabled;
    append_list_tail(&town_movie_callback_list, &town_movie_music_hold_node);
    enabled = 1;
    scene_music_hold = enabled;
    scene_music_hold = 1;
}
