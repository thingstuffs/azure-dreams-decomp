#include "ovmovie.h"
#include "common.h"
#include "engine/movie.h"
#include "engine/resource.h"
#include "slus/data.h"

/* Script call 167: plays a stream file of media_start_sectors, then loads the files of dispatch entry 0 again.
 * frame_control: the number of the last frame, and the flags of movie_frame_control. */
void town_movie_exe(s32 file, s32 frame_control) {
    s32 start_sector = media_start_sectors[file];

    movie_frame_control = frame_control;
    movie_start_sector = start_sector;
    play_selected_movie_and_restore_display();
    load_dispatch_entry_files(0);
}
