#include "common.h"
#include "slus/data.h"
#include "engine/movie.h"
#include "shared/game_work.h"


extern MovieListNode town_movie_buffer_callback_node;
/* Append the first town movie callback node. */
void append_global_buffers_to_movie_list(void)
{
    append_list_tail(&town_movie_callback_list, &town_movie_buffer_callback_node);
}
