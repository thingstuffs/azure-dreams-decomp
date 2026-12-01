#ifndef TOWN_SCENE_RESOURCE_H
#define TOWN_SCENE_RESOURCE_H

#include "common.h"


/* init_okami_give_cape_state.c */
void init_okami_give_cape_state(void);

void reset_resource_entry(s32 index);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void reserve_twch_load(s32 character_id);

void reserve_tw_mon_load(s32 reservation_value);

extern u8 D_80526640[];

extern u8 D_80080F48;
extern u8 D_80080F98;
extern u8 gym_test_string_format[];
extern u8 gym_timer_format[];
extern u8 D_8001FD7A[];
extern u8 D_8052B2A4[];

#endif
