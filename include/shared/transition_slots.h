#ifndef SHARED_TRANSITION_SLOTS_H
#define SHARED_TRANSITION_SLOTS_H

/* runtime_transition_slots: eight 8-byte slots just below the global work block.
 * reserve_transition_slot(type, param) scans from slot 7 down for type == 0 (free), stores type, 0, param and
 * 0 and returns the index (-1 if all are used). tick_screen_fade_slots services slots of type 5 and 6 and
 * frees them (type = 0). The dungeon takes a type 6 slot with param 0x20 on a type 3 tile and sets unk_6 = 1. */
/* One of eight resident transition slots initialized by reserve_transition_slot.
 * tick_screen_fade_slots services absolute types 5 and 6 and frees completed fades. */
typedef struct TransitionSlot {
    /* 0x0 */ short type; /* slot kind: zero is free; absolute 5 decreases fade intensity, absolute 6 increases it */
    /* 0x2 */ short elapsed_frames; /* elapsed fade-update counter for types 5/6; cleared when reserving a slot */
    /* 0x4 */ short param; /* reservation parameter; fade types 5/6 interpret it as duration in updates */
    /* 0x6 */ short blend_mode; /* fade blend selector for types 5/6: zero subtracts, nonzero adds */
} TransitionSlot;

extern TransitionSlot runtime_transition_slots[8];

#endif
