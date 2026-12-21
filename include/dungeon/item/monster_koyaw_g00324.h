#ifndef DUNGEON_ITEM_MONSTER_KOYAW_G00324_H
#define DUNGEON_ITEM_MONSTER_KOYAW_G00324_H
/* Monster koyaw shared declarations. */

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/game_work.h"

extern CVECTOR neutral_status_tint_color;
extern CVECTOR confused_status_tint_color;
extern CVECTOR mp_empty_status_tint_color;
extern CVECTOR poisoned_status_tint_color;
extern CVECTOR blind_status_tint_color;
extern CVECTOR paralyzed_status_tint_color;

/* Functions defined in this translation unit. */
void compute_pulsing_tint_offsets(const CVECTOR *src, s8 *dst);

#endif
