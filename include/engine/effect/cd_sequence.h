#ifndef ENGINE_EFFECT_CD_SEQUENCE_H
#define ENGINE_EFFECT_CD_SEQUENCE_H
#include "common.h"
#include "shared/object_node.h"
struct Controller;
typedef struct CdCueSequenceFrame {
    s16 tick;
    u16 x;
    u16 y;
    s16 line_units;
    u8 *left_text;
    u8 *right_text;
} CdCueSequenceFrame;
/* Body of each of the sixteen shaded line nodes a cue sequence creates (init_shaded_line_effect; the node's update
 * routine is update_shaded_line_effect): the sequence sets activation_state to 1 and the line's position and width
 * from its frame; the update then draws, slides and lifts the line and steps back to state 0. */
typedef struct ShadedLineEffectBody {
    /* 0x00 */ s16 state;
    /* 0x02 */ s16 timer;
    /* 0x04 */ s16 rows_moved; /* rows copied up so far while the line lifts (state 4, up to 16) */
    /* 0x06 */ s16 activation_state; /* 1 when the sequence starts the line, 2 while it runs, 0 when idle */
    /* 0x08 */ s16 slot; /* the node's index in the sequence; selects its sixteen VRAM rows */
    /* 0x0A */ s16 x;
    /* 0x0C */ s16 y;
    /* 0x0E */ s16 line_width;
    /* 0x10 */ s16 line_x;
} ShadedLineEffectBody;
typedef struct CdCueSequenceBody {
    struct Controller *owner; /* the cd cue controller that created the sequence (create_cd_cue_effect) */
    s16 state;
    u16 timer;
    s16 slot_index;
    s16 trigger;
    CdCueSequenceFrame *frame;
    ObjectNodeHeader *children[16];
} CdCueSequenceBody;
#endif
