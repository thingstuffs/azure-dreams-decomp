#include "common.h"
#include "slus/data.h"
#include "engine/movie.h"
#include "town/scene/effect.h"


void queue_town_files_reload(void) {
    append_list_tail(&town_callbacks_before_sound, &reload_town_files_and_reserve_character_3_callback);
}
