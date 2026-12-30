#include "common.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/position_handlers.h"

/* Selects height_interpolation_direction_frames and installs interpolate_actor_height_until_timeout with action count four. */
void init_height_interpolation_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                      struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(height_interpolation_direction_frames, player, sprite);
    player->action_callback = interpolate_actor_height_until_timeout;
    player->timer = 4;
}
