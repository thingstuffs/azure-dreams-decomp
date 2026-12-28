#include "slus/map_state.h"
#include "shared/movie_list.h"
#include "slus/data.h"
#include "slus/gp_d92c_owned.h"
#include "shared/game_work.h"

#include "engine/movie.h"
#include "town/scene.h"

#include "town/data.h"
/* Appends the scene node to town_callbacks_before_sound and sets scene_music_hold. */
void queue_town_characters_and_hold_music(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1)
{
    append_list_tail(&town_callbacks_before_sound, &reserve_town_characters_6_and_3_callback);
    scene_music_hold = 1;
    scene_music_hold = 1;
}
