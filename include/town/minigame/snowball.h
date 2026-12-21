#ifndef TOWN_MINIGAME_SNOWBALL_H
#define TOWN_MINIGAME_SNOWBALL_H

#include "common.h"
#include "shared/vector.h"

extern void *snowball_scoreboard_column_labels[];
extern void *snowball_scoreboard_row_label_pointer[];
extern void *snowball_banner_text_pointer[];
extern s32 snowball_total_score_text[];
struct TownCollectionSequence;

/* The target creator retains the sequence. Its hit test sets flags bit zero,
 * and the target updater launches the sprite and advances the fade. */
typedef struct SnowballTargetBody {
    struct TownCollectionSequence *sequence;
    s16 mode;
    s16 timer;
    u16 flags;
} SnowballTargetBody;

extern u8 snowball_actor_walk_frames[];
extern u8 snowball_actor_turn_frames[];
extern u8 snowball_actor_halt_frames[];
extern u8 snowball_actor_stride_frames[];
extern u8 snowball_actor_fadeout_frames[];
extern u8 snowball_actor_finish_frames[];
extern u8 snowball_actor_throw_frames[];

typedef UnsignedPair16 SnowballTargetPosition;

typedef struct PtrSet {
    void *ptr[3];
} PtrSet;

extern PtrSet snowball_target_launch_animations;
/* Eight target slots for each round, immediately before the column labels. */
extern SnowballTargetPosition snowball_target_spawn_positions[8][8];

extern struct CollisionBounds snowball_actor_collision_bounds;

#endif
