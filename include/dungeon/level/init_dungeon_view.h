#ifndef MODULE_DUNGEON_OVL_51E800_H
#define MODULE_DUNGEON_OVL_51E800_H

#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "sdk/libgte.h"

extern u8 monster_spawn_records[];
extern u8 lower_draw_context[0x1C];

static __inline__ void set_light_vectors(GameView *view_state, s16 x, s16 y) {
    view_state->light_matrix.m[0][0] = x;
    view_state->light_matrix.m[0][1] = y;
    view_state->light_matrix.m[0][2] = x;
    view_state->light_matrix.m[1][0] = -x;
    view_state->light_matrix.m[1][1] = -y;
    view_state->light_matrix.m[1][2] = -x;
    view_state->light_matrix.m[2][0] = 0;
    view_state->light_matrix.m[2][1] = 0;
    view_state->light_matrix.m[2][2] = 0;
}

/* Initializes lighting, projection, and viewport state and selects the floor monster table. */
#endif
