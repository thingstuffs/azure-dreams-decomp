#include "slus/map_state.h"
#include "common.h"
#include "slus/data.h"
#include "engine/movie.h"
#include "shared/game_work.h"
#include "town/scene/movie_callback_data.h"

/* Append the first town movie callback node. */
void queue_movie_and_town_load(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1)
{
    append_list_tail(&town_callbacks_before_sound, &play_movie_and_load_town_callback);
}
