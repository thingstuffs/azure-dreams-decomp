#ifndef TOWN_SCENE_RESOURCE_RESOURCE_INSTALL_G00520_H
#define TOWN_SCENE_RESOURCE_RESOURCE_INSTALL_G00520_H
/* Resource install shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8008D588, CL:town/func_8008D5BC, CL:town/func_8008D630, CL:town/func_8008D6EC, CL:town/func_8008D7CC, CL:town/func_8008D850, CL:town/func_8008D988, PD:town/engine:800CF720. */

#include "common.h"
#include "shared/resident_resources.h"
#include "town/scene/resource.h"


typedef struct {
    u8 pad0[8];
    u32 flags0;
    u32 flags1;
} Item;

typedef struct {
    u8 pad0[0x48];
    u8 *script;
    u8 pad4C[0x14];
    s32 value60;
    u8 pad64[0x34];
    Item *item98;
} Object;

extern u32 *packed_resource_descriptor_table_pointer;
#include "engine/scene/command_words.h"
extern s32 sum_resource_bytes(s32);
extern void shift_resource_entries_and_data(s32, s32);
s32 find_resource_index_by_key(s32 targetField0, s32 targetField1, s32 targetField2);
/* extern */
void move_resource_to_front(s32);

/* Functions defined in this translation unit. */
u32 *find_packed_resource_descriptor(s32 flag_bit, s32 high_key, s32 low_key);
s32 install_resource_descriptor_at_front(s32 kind, s32 state, s32 value, s32 start_index);
void ensure_resource_at_front(s32 kind, s32 state, s32 value);
void submit_object_resource_data(Object *object);

#endif
