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
 * advance_sprite_frame_sequence steps to the next entry, where kind 0 ends the sequence and kind 1 continues at the
 * entry its source points at. */
typedef struct AnimationFrameEntry {
    /* 0x00 */ unsigned short duration; /* frame rate/delay value divided by animation_tick_scale before storage at sprite +5 */
    /* 0x02 */ short kind; /* 0 ends the sequence; 1 continues at the frame entry source points at */
    /* UNION: an offset until relocate_sprite_metadata_pointers has moved it; then set_sprite_group_frame copies it into the
     * sprite as the part commands of the frame. For kind 1 it is `jump`, the frame entry to continue at. */
    /* 0x04 */ union {
        s32 offset;
        struct SpritePartCommand *commands;
        struct AnimationFrameEntry *jump; /* kind 1: the entry to continue at */
    } source;
} AnimationFrameEntry;

/* AnimationFrameEntry.kind determines how to read the frame source. */
enum AnimationEntryKind {
    ANIM_ENTRY_END = 0, /* Stop advancing and mark the sequence as ended */
    ANIM_ENTRY_JUMP = 1, /* Continue at source.jump and reset the frame index */
    ANIM_ENTRY_PARTS = 2, /* Read source.commands as a chain of sprite parts */
};

#endif
