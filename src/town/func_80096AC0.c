/* Recovered retail twin. */
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"



/* Selects height_interpolation_direction_frames and installs interpolate_actor_height_until_timeout with action count four. */
void init_height_interpolation_action(TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(&height_interpolation_direction_frames, record, sprite);
    record->action_callback = interpolate_actor_height_until_timeout;
    record->timer = 4;
}
