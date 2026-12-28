#include "common.h"

#include "engine/movie.h"
#include "engine/town.h"
#include "slus/data.h"


/* Appends load_town_start_resources_callback to town_callbacks_before_sound. */
void queue_load_town_start_resources(void) {
    append_list_tail(&town_callbacks_before_sound, &load_town_start_resources_callback);
}
