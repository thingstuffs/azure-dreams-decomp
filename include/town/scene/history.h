#ifndef TOWN_SCENE_HISTORY_H
#define TOWN_SCENE_HISTORY_H
/* Town group history */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8046C280, CL:town/func_8046C414, CL:town/func_80477674, CL:town/func_8047BE74, PD:town/image_3ef000:8001B0D0, PD:town/ll34_400000_80016000:80018E44. */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

typedef struct {
    s16 vx;
    s16 vy;
    s32 unused;
} Entry;

typedef struct {
    s16 flag;
    s16 unused;
    Entry *entries;
} Lookup;

#include "town/scene/event.h"
extern s8 D_8001916C[];
extern s32 D_80019178[];
extern s32 *history_head_label;
extern s32 history_vertex_x_label[];
extern s8 D_80019190[];

/* Functions defined in this translation unit. */
void prepend_entry_to_group_history(s32 entry_index, s32 lookup_arg1, s32 lookup_arg2, s32 lookup_arg3);
void *get_indexed_vertex_and_trace(s32 group, s32 n, s32 lookup_variant);

extern s32 D_80019548[];

extern Lookup group_history_slots[][3];

#endif
