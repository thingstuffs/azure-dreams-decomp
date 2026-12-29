#ifndef TOWN_SCENE_EVENT_HOME_DISPATCH_DATA_H
#define TOWN_SCENE_EVENT_HOME_DISPATCH_DATA_H

#include "common.h"
#include "shared/town_event_state.h"

/* By TownEventState.selected_entry; at least eight pairs, the length is not established. Selectors 9
 * and 10 take entry 1. */
extern TownEventArgumentPair16 home_event_dispatch_argument_pairs[];
extern void *home_saved_entry_event_data_pointers[];

extern s32 town_selected_player_entry_values[];

extern TownEventArgumentPair16 home_dispatch_selector_three_to_eight_data[];
extern s32 home_player_saved_entry_values[];
extern s32 home_nonplayer_saved_entry_values[];

#endif
