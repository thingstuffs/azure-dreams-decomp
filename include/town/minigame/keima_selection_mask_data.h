#ifndef TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H
#define TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H

#include "common.h"

/* The race bet: one bit for each runner chosen, zero for no bet. update_race_track_bet_menu sets it,
 * update_race_track_minigame compares it with the bits of the first two finishers, and
 * randomize_race_track_payout_factors clears it when setting payouts. */
extern s16 keima_selection_mask;

#endif
