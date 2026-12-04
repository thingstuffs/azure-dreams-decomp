#include "shared/movie_list.h"
#include "common.h"
#include "engine/movie.h"
#include "m2c_compat.h"
#include "engine/audio.h"
#include "slus.h"
#include "slus/gp_d92c_owned.h"
#include "town/scene.h"
#include "slus/data.h"

extern MovieListNode town_transition_music_hold_node;

/* Appends the transition node to town_transition_callback_list, sets scene_music_hold and queues the transition sound. */
void queue_transition_music_hold(void) {
    append_list_tail(&town_transition_callback_list, &town_transition_music_hold_node);
    scene_music_hold = 1;
    SD_Call(0xBF);
    drain_audio_commands_and_service_channels();
}
