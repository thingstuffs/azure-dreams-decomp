#ifndef DUNGEON_ACTOR_APPLY_ACTOR_STATUS_TINT_H
#define DUNGEON_ACTOR_APPLY_ACTOR_STATUS_TINT_H
/* Monster koyaw shared declarations. */

#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/game_work.h"
#include "shared/sprite_frame_state.h"

extern CVECTOR neutral_status_tint_color;
extern CVECTOR confused_status_tint_color;
extern CVECTOR mp_empty_status_tint_color;
extern CVECTOR poisoned_status_tint_color;
extern CVECTOR blind_status_tint_color;
extern CVECTOR paralyzed_status_tint_color;

void compute_pulsing_tint_offsets(const CVECTOR *src, SpriteColor *color);

#endif
