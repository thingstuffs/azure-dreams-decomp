#ifndef TOWN_MINIGAME_SNOWBALL_H
#define TOWN_MINIGAME_SNOWBALL_H

#include "common.h"

extern void *D_80026EE0[];
extern void *D_80026F04[];
extern void *D_80026F08[];
extern s32 snowball_total_score_text[];
extern u8 snowball_actor_walk_frames[];
extern u8 snowball_actor_turn_frames[];
extern u8 snowball_actor_halt_frames[];
extern u8 snowball_actor_stride_frames[];
extern u8 snowball_actor_fadeout_frames[];
extern u8 snowball_actor_finish_frames[];
extern u8 snowball_actor_throw_frames[];

typedef struct {
    u16 x;
    u16 y;
} D_80026DE0Entry;

typedef struct PtrSet {
    void *ptr[3];
} PtrSet;

extern PtrSet snowball_target_launch_animations;
extern D_80026DE0Entry D_80026DE0[3][8];

#endif
