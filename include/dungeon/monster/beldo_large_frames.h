/* Large Beldo selects directional frames by form and action, with separate tables for sleeping and waking. */
#ifndef DUNGEON_MONSTER_BELDO_LARGE_FRAMES_H
#define DUNGEON_MONSTER_BELDO_LARGE_FRAMES_H

#include "common.h"

extern u8 beldo_mid_form_direction_frames[];
extern u8 beldo_large_reset_direction_frames[];
extern u8 beldo_mid_form_spell_direction_frames[ ];
extern u8 beldo_initial_form_hurt_direction_frames[];
extern u8 beldo_initial_form_direction_frames[];
extern u8 beldo_final_form_direction_frames[];
extern u8 beldo_large_sleep_direction_frames[];
extern u8 beldo_variant_form_direction_frames[];
extern u8 beldo_large_wake_direction_frames[];

extern u8 beldo_slow_bob_direction_frames[ 16 ];

extern u8 beldo_fast_bob_direction_frames[ 16 ];
extern u8 beldo_variant_form_move_direction_frames[ 8 ];
extern u8 beldo_initial_form_move_direction_frames[ 8 ];
extern u8 beldo_large_strike_direction_frames[ ];
extern u8 beldo_mid_form_move_direction_frames[ 8 ];
extern u8 beldo_final_form_move_direction_frames[ 8 ];
extern u8 beldo_variant_form_spell_direction_frames[ ];
extern u8 beldo_initial_form_spell_direction_frames[ ];

/* Beldo's pose selects a block of eight facing entries in the idle and spell frame tables. */
enum BeldoFormFrameOffset {
    BELDO_FIRST_FRAME_OFFSET = 0, /* Use the initial form's facing entries at the start of the table */
    BELDO_UNUSED_FRAME_OFFSET = 8, /* Select the facing entries reserved for the unused form */
    BELDO_SECOND_FRAME_OFFSET = 16, /* Select the facing entries for the form after the first transformation */
    BELDO_THIRD_FRAME_OFFSET = 24, /* Select the facing entries for the form after the second transformation */
};

#endif
