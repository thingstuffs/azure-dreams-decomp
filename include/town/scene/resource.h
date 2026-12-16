#ifndef TOWN_SCENE_RESOURCE_H
#define TOWN_SCENE_RESOURCE_H

#include "common.h"
#include "shared/resident_resources.h"


/* init_okami_give_cape_state.c */
void init_okami_give_cape_state(void);

void reset_resource_entry(s32 index);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void reserve_twch_load(s32 character_id);
void load_reserved_slot_resources(void);

void reserve_tw_mon_load(s32 reservation_value);

extern u8 D_80526640[];

extern u8 D_80080F48;
extern u8 D_80080F98;
extern u8 gym_test_string_format[];
/* Body of the counter node allocated by create_resource_pair_object. */
typedef struct GymTimerBody {
    u8 pad_00[2];
    u16 counter;
} GymTimerBody;

void increment_counter_and_load_resource(GymTimerBody *record);
extern u8 gym_timer_format[];
extern u8 D_8001FD7A[];
extern u8 D_8052B2A4[];

#endif
