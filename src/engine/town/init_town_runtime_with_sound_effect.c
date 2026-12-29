#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/map/resource.h"
#include "town/map/sound_selection_g00648.h"


/* Set sound bank 0xD as pending, then load the town sprite bundle and set up the town objects. */
void init_town_runtime_with_sound_effect(void) {
    town_se_reserve(0xD, TOWN_SOUND_UNSET);
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
}
