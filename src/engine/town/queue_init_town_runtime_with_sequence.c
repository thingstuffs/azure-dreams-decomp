#include "common.h"

#include "engine/movie.h"
#include "engine/town.h"
#include "slus/data.h"


/* Appends init_town_runtime_with_sequence_callback to town_callbacks_before_sound. */
void queue_init_town_runtime_with_sequence(void) {
    append_list_tail(&town_callbacks_before_sound, &init_town_runtime_with_sequence_callback);
}
