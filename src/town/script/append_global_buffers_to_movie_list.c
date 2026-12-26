#include "slus/map_state.h"
#include "common.h"
#include "slus/data.h"
#include "engine/movie.h"
#include "shared/game_work.h"
#include "town/scene/movie_callback_data.h"

/* Append the first town movie callback node. */
void append_global_buffers_to_movie_list(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1)
{
    append_list_tail(&town_movie_callback_list, &town_movie_buffer_callback_node);
}
