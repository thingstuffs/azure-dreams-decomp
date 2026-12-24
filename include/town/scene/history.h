#ifndef TOWN_SCENE_HISTORY_H
#define TOWN_SCENE_HISTORY_H
/* Town group history */

#include "common.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

typedef struct {
    s16 vx;
    s16 vy;
    s32 unused;
} HistoryVertex;

typedef struct {
    s16 flag;
    s16 unused;
    HistoryVertex *entries;
} Lookup;

#include "town/scene/event.h"
extern s32 *history_head_label;
extern s32 history_vertex_x_label[];

/* Functions defined in this file. */
void prepend_entry_to_group_history(s32 entry_index, s32 lookup_arg1, s32 lookup_arg2, s32 lookup_arg3);
HistoryVertex *get_indexed_vertex_and_trace(s32 group, s32 n, s32 lookup_variant);


extern Lookup group_history_slots[][3];

#endif
