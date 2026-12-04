#ifndef SLUS_GP_SPLIT_STORAGE_H
#define SLUS_GP_SPLIT_STORAGE_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "shared/game_work.h"

/* S_80083164: state/generation counter global; only offset 0 (u16) is
 * ever read across the sibling family (pack_texture_into_vram_wide/pack_texture_into_vram_narrow/
 * func_8003E758). Declared >8 bytes (padded out to the next known
 * symbol D_80083170) to force %hi/%lo addressing instead of $gp-rel. */
struct S_80083164 {
    u16 field_0;
    u8 pad2[0xA];
};



/* Advances shared scroll coordinates, resetting them when the session generation changes. */

extern u16 sprite_pack_row_cursor;
extern u16 sprite_pack_column_cursor;
extern u16 sprite_pack_max_row_step;

#endif
