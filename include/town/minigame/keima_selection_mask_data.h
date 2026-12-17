#ifndef TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H
#define TOWN_MINIGAME_KEIMA_SELECTION_MASK_DATA_H

#include "common.h"

/* Signed mask for the current race track selection.
 * update_race_track_selection_menu updates the selected entries.
 * update_race_track_minigame copies and tests the mask.
 * randomize_race_track_payout_factors clears it when setting payouts. */
extern s16 keima_selection_mask;

typedef struct {
    u16 value[6];
} __attribute__((packed)) KeimaPairBetMasks;

extern KeimaPairBetMasks race_track_pair_bet_masks;
extern u8 race_selection_second_panel_data[];

#endif
