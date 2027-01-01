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
    /* 0x04 */ s16 rows_moved; /* Rows copied left so far in state 4, working from the bottom of the 16-row strip. */
    /* 0x06 */ s16 activation_state; /* 1 when the sequence starts the line, 2 while it runs, 0 when idle */
    /* 0x08 */ s16 slot; /* the node's index in the sequence; selects its sixteen VRAM rows */
    /* 0x0A */ s16 x;
    /* 0x0C */ s16 y;
    /* 0x0E */ s16 line_width;
    /* 0x10 */ s16 line_x;
} ShadedLineEffectBody;

/* ShadedLineEffectBody.activation_state controls reuse of each cue line. */
enum CueLineActivation {
    CUE_LINE_IDLE = 0, /* Allow the next timed frame to claim this line */
    CUE_LINE_REQUESTED = 1, /* Ask the waiting line to display the new frame */
    CUE_LINE_RUNNING = 2, /* Reserve the line until the animation hides its sprite */
};

/* Values of ShadedLineEffectBody.state. */
enum CueLineState {
    CUE_LINE_WAIT = 0, /* Wait for a cue, then show and position the sprite and draw the first line */
    CUE_LINE_LEAD_IN = 1, /* The line moves right alone for 16 ticks before the sprite starts moving */
    CUE_LINE_SLIDE_IN = 2, /* For 48 ticks the sprite moves right eight units per tick while the line moves six */
    CUE_LINE_HOLD = 3, /* Keep drawing the stationary line below the sprite for 80 ticks */
    /* Copy 16 VRAM rows from bottom to top, moving the shaded line up as the image appears */
    SHADED_LINE_COPY_ROWS = 4,
    CUE_LINE_HOLD_REVEALED = 5, /* Leave the revealed sprite in place for 80 ticks */
    CUE_LINE_SLIDE_OUT = 6, /* Slide the sprite left eight units per tick for 48 ticks */
    CUE_LINE_HIDE = 7, /* Hide the sprite and clear its cue, counters and coordinates for reuse */
};

enum CueSequencePhase {
    CUE_SEQUENCE_WAIT = 0,
    CUE_SEQUENCE_ROWS = 1,
    CUE_SEQUENCE_DRAIN = 2
};

typedef struct CdCueSequenceBody {
    struct Controller *owner; /* the cd cue controller that created the sequence (create_cd_cue_effect) */
    s16 state;
    s16 timer;
    s16 slot_index;
    s16 trigger;
    CdCueSequenceFrame *frame;
    ObjectNodeHeader *children[16];
} CdCueSequenceBody;

/* Each cue text slot occupies matching rows in two VRAM columns. */
enum CueTextLayout {
    CUE_TEXT_ROWS = 16, /* Reserve this many scanlines per cue for clearing, drawing and revealing the text */
    CUE_TEXT_LEFT_X = 896, /* Draw the first string here and copy the revealed rows into this column */
    CUE_TEXT_RIGHT_X = 960, /* Draw the replacement text in this column before revealing it row by row */
};

#endif
