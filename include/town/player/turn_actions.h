#ifndef TOWN_PLAYER_TURN_ACTIONS_H
#define TOWN_PLAYER_TURN_ACTIONS_H

#include "common.h"
#include "shared/town_object.h"

void init_quarter_turn_motion_action(TownObjectRecord *object, void *unused, void *handler_context);
void init_half_turn_motion_action(TownObjectRecord *object, void *unused, void *handler_context);
void init_three_quarter_turn_motion_action(TownObjectRecord *object, void *unused, void *handler_context);
void init_object_countdown_action(TownObjectRecord *object, void *unused, void *handler_context);

#endif
