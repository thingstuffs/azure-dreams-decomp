#ifndef TOWN_SCENE_RESOURCE_H
#define TOWN_SCENE_RESOURCE_H

#include "common.h"

typedef struct TownPackedResource {
    u32 flags;
    s32 present;
} TownPackedResource;

/* The window initializer publishes this context at 0x80016000.
 * submit_object_resource_data also fills the first six words for the
 * current object. The cache helpers use its buffer at +0x2C. */
typedef struct func_8009FE60_TownState {
    s32 slot;
    s32 bank;
    s32 entry_index;
    s32 resource_id;
    s32 extra_group;
    s32 extra_id;
    u32 *event_flags;
    s32 *script_variables;
    struct TownServiceTable *services;
    struct TownResourceLinks *links;
    u8 pad_28[4];
    u8 *cache_buffer;
    struct TownSceneBanks *banks;
    TownPackedResource *resources;
    struct GameState *game;
    struct TownBuildingSlotRectangle *rectangles;
    u8 *progress;
} func_8009FE60_TownState;

extern func_8009FE60_TownState town_resource_context;
void ensure_packed_resource_list(TownPackedResource *entries_in);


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
