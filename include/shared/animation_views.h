#ifndef SHARED_ANIMATION_VIEWS_H
#define SHARED_ANIMATION_VIEWS_H
#include "common.h"
#include "sdk/libgte_matrix.h"

struct SpritePartCommand;
/* 22-byte entry of a model animation: a rotation and a byte translation. copy_anim_entry_and_widen_fields and
 * copy_effect_transform expand it into the MATRIX of the current frame. */
typedef struct AnimEntry {
    s16 m[3][3];
    s8 t[3]; /* widened to the matrix translation */
    s8 enabled; /* zero: copy_effect_transform scales the copied matrix to zero */
} AnimEntry;

/* Eight-byte animation frame entry: SpriteFrameState.frame_entry points at one. Frame selection divides its value
 * by animation_tick_scale into the sprite's frame_ticks and copies its source into the sprite;
 * advance_actor_step_sequence steps to the next entry, where kind 0 ends the sequence and kind 1 continues at the
 * entry its source points at. */
typedef struct AnimationFrameEntry {
    /* 0x00 */ unsigned short value; /* frame rate/delay value divided by animation_tick_scale before storage at sprite +5 */
    /* 0x02 */ short kind; /* 0 ends the sequence; 1 continues at the frame entry source points at */
    /* 0x04 */ struct SpritePartCommand *source; /* the frame's sprite command source; for kind 1 the frame entry to continue at */
} AnimationFrameEntry;

#endif
