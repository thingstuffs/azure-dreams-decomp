#ifndef OVMOVIE_GAME_MOVIE_PLAYBACK_G01063_H
#define OVMOVIE_GAME_MOVIE_PLAYBACK_G01063_H
/* Game movie playback and display lifecycle. */

/* Prepares the frame buffers and display for movie playback. */
#include "ovmovie/movie_display_setup_g00426.h"
/* Decodes and displays movie frames. */
#include "ovmovie/movie_frame_playback_g00427.h"

/* Functions defined in this translation unit. */
void play_selected_movie_and_restore_display(void);

#endif
