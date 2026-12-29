#include "ovmovie.h"
#include "common.h"

#include "engine/movie.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Plays a stream file of media_start_sectors from the top line of the screen, then loads the files of dispatch
 * entry 0 again. */
void play_movie_with_fixed_display_flag(s32 file, s32 last_frame)
{
    s32 start_sector = media_start_sectors[file];

    movie_frame_control = last_frame | MOVIE_FROM_TOP;
    movie_start_sector = start_sector;
    play_selected_movie_and_restore_display();
    load_dispatch_entry_files(0);
}
