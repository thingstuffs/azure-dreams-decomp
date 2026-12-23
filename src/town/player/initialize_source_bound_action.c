#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/player.h"

   /* Initialize the record with its handler, count, and a value from the source record. */
void initialize_source_bound_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(attack_wind_up_direction_frames, player, sprite);
    player->action_callback = &update_ground_timed_action;
    player->timer = 5;
    player->move_target_z = position->z.w.i;
}
