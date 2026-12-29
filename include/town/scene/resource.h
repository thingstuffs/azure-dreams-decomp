#ifndef TOWN_SCENE_RESOURCE_H
#define TOWN_SCENE_RESOURCE_H

#include "common.h"
#include "engine/scene/command_words.h"
#include "shared/resident_resources.h"


/* init_okami_give_cape_state.c */
void init_okami_give_cape_state(void);

/* The deferred list passes the four words stored with each callback; a callback lists those that it reads. */
void play_movie_and_load_town(void);
void reserve_town_characters_6_and_3(void);
void reload_town_files_and_reserve_character_3(void);
void reserve_town_character_3(void);
void load_nametwin_and_queue_character_two(void);

void reset_resource_entry(s32 index);

/* Functions and data declared for other files. */
void reserve_twch_load(s32 character_id);
void load_reserved_slot_resources(void);


extern u8 gym_test_format_argument[];

extern CdReadCommand town_init_runtime_resource_key_a;
extern CdReadCommand town_init_runtime_resource_key_b;
extern u8 gym_test_string_format[];
/* Body of the counter node allocated by old_gym_initialize. */
typedef struct GymTimerBody {
    u8 pad_00[2];
    u16 counter;
} GymTimerBody;

extern u8 gym_timer_format[];
s32 has_listed_resource_in_slots(void);
s32 find_queued_reusable_character_resource(void);

#endif
