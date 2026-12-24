#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/player.h"

/* Starts the wind-up of the attack with a leap: five ticks of update_ground_timed_action. Keeps the height at the start. */
void begin_town_leap_attack_wind_up(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(attack_wind_up_direction_frames, player, sprite);
    player->action_callback = &update_ground_timed_action;
    player->timer = 5;
    player->move_target_z = position->z.w.i;
}
