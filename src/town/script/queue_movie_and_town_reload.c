#include "shared/movie_list.h"
#include "common.h"
#include "engine/movie.h"
#include "engine/audio.h"
#include "slus.h"
#include "engine/scene/transition_audio_and_timing.h"
#include "town/scene.h"
#include "slus/data.h"

#include "town/data.h"

/* Appends play_movie_and_reload_town_files_callback to the transition list, sets scene_music_hold and quickly fades out the
 * music. */
void queue_movie_and_town_reload(void) {
    append_list_tail(&town_callbacks_after_sound, &play_movie_and_reload_town_files_callback);
    scene_music_hold = SCENE_MUSIC_HOLD;
    SD_Call(AUDIO_FADE_ALL_FAST);
    drain_audio_commands_and_service_channels();
}
