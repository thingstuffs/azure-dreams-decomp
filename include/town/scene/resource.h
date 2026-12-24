#ifndef TOWN_SCENE_RESOURCE_H
#define TOWN_SCENE_RESOURCE_H

#include "common.h"
#include "engine/scene/command_words.h"
#include "shared/resident_resources.h"


/* init_okami_give_cape_state.c */
void init_okami_give_cape_state(void);

/* The deferred list passes the four words stored with each callback. */
void initialize_resources(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reserve_movie_resources_for_ids_6_and_3(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void load_global_movie_resources(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reserve_movie_resource_id_3(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void reserve_movie_resources_mode_2(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

void reset_resource_entry(s32 index);

/* Functions and data declared for other files. */
void reserve_twch_load(s32 character_id);
void load_reserved_slot_resources(void);


extern u8 gym_test_format_argument[];

extern CdReadCommand town_init_runtime_resource_key_a;
extern CdReadCommand town_init_runtime_resource_key_b;
extern u8 gym_test_string_format[];
/* Body of the counter node allocated by create_resource_pair_object. */
typedef struct GymTimerBody {
    u8 pad_00[2];
    u16 counter;
} GymTimerBody;

void increment_counter_and_load_resource(GymTimerBody *body);
extern u8 gym_timer_format[];

#endif
