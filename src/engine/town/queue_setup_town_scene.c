#include "common.h"

#include "engine/movie.h"
#include "engine/town.h"
#include "slus/data.h"


/* Appends setup_town_scene_callback to town_callbacks_before_sound. */
void queue_setup_town_scene(void) {
    append_list_tail(&town_callbacks_before_sound, &setup_town_scene_callback);
}
