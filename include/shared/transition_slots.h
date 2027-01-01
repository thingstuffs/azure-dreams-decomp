#ifndef SHARED_TRANSITION_SLOTS_H
#define SHARED_TRANSITION_SLOTS_H

/* TransitionSlot.type */
enum ScreenFadeType {
    SCREEN_FADE_FREE = 0,
    SCREEN_FADE_IN = 5, /* the cover over the picture gets weaker */
    SCREEN_FADE_OUT = 6 /* the cover gets stronger */
};

/* TransitionSlot.blend_mode */
enum ScreenFadeBlend {
    SCREEN_FADE_SUBTRACT = 0,
    SCREEN_FADE_ADD = 1
};

/* runtime_transition_slots: eight 8-byte slots just below the global work block.
 * reserve_transition_slot(type, duration) takes the last free slot and returns its index, -1 if all are used.
 * tick_screen_fade_slots draws a step of each fade and frees the slot when the fade is over. */
typedef struct TransitionSlot {
    /* 0x0 */ short type; /* enum ScreenFadeType; the sign is ignored */
    /* 0x2 */ short elapsed_frames; /* updates since the start of the fade */
    /* 0x4 */ short duration; /* duration of the fade in updates */
    /* 0x6 */ short blend_mode; /* zero subtracts the cover, nonzero adds it */
} TransitionSlot;

extern TransitionSlot runtime_transition_slots[8];

#endif
