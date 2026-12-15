#ifndef SHARED_ANIMATION_VIEWS_H
#define SHARED_ANIMATION_VIEWS_H
#include "common.h"
/* Byte-matching workaround: retain the packed four-word copy for animation
 * entries with a 0x16 stride and only two-byte alignment. A naturally
 * two-aligned spelling remains a follow-up; this is not a final game layout. */
typedef struct { s32 words[4]; } __attribute__((packed)) PackedWords4;
/* One animation entry; the explicit tail byte preserves its measured stride. */
/* Borrowed 22-byte animation table entry; copy_anim_entry_and_widen_fields expands it into a current-frame block.
 * The animation owner supplies the table; its allocator is not established here. */
typedef struct AnimEntry {
    PackedWords4 words;
    s16 m22;
    s8 tx; /* widened to dst->field_14 */
    s8 ty; /* widened to dst->field_18 */
    s8 tz; /* widened to dst->field_1C */
    s8 enabled; /* zero: copy_effect_transform scales the copied matrix to zero */
} AnimEntry;
/* The 0x20-byte current-frame block copy_anim_entry_and_widen_fields expands an AnimEntry into: the four
 * leading words copied, the halfword and the three signed bytes widened to words. */
typedef struct AnimFrame {
    PackedWords4 words;
    s16 m22;
    s16 pad_12;
    s32 tx;
    s32 ty;
    s32 tz;
} AnimFrame;

/* Eight-byte animation frame entry: SpriteFrameState.frame_entry points at one. Frame selection divides its value
 * by animation_tick_scale into the sprite's frame_ticks and copies its source into the sprite;
 * advance_actor_step_sequence steps to the next entry, where kind 0 ends the sequence and kind 1 continues at the
 * entry its source points at. */
typedef struct AnimationFrameEntry {
    /* 0x00 */ unsigned short value; /* frame rate/delay value divided by animation_tick_scale before storage at sprite +5 */
    /* 0x02 */ short kind; /* 0 ends the sequence; 1 continues at the frame entry source points at */
    /* 0x04 */ void *source; /* the frame's sprite command source; for kind 1 the frame entry to continue at */
} AnimationFrameEntry;

#endif
