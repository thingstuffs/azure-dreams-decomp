#ifndef SHARED_DUNGEON_DELAY_VIEWS_H
#define SHARED_DUNGEON_DELAY_VIEWS_H
#include "common.h"
/* One shared game-view inventory for the delayed-effect producers and callbacks. */
/* Parent work for the delayed targeted effect at node +0x20. Child callbacks
 * set the activity word while the parent waits for its last particles to fade. */
typedef struct DelayedTargetEffect {
    struct ActorRecord *owner;
    struct { u16 flags; } *animation;
    u8 pad_08;
    u8 variant;
    s16 state;
    u8 pad_0C[0x44];
    s16 timer;
    s16 child_activity;
} DelayedTargetEffect;

/* Delayed-effect work at node +0x20, reserved by allocate_list_node.
 * brighten_accelerate_and_fade_effect advances its brightness, rising and fade phases. */
typedef struct DelayParticle {
    /* PAD: Bytes 0x04-0x47, 0x4E-0x4F keep the body layout. No use after node clearing in source or traces. */
    void * owner; /* owner work pointer; its +0x52 child-activity bit is set during updates */
    u8 pad_04[0x44];
    u16 timer; /* phase countdown in update ticks; reset to 16 before the rising phase */
    s16 fade_step; /* per-update colour decrement */
    s16 phase; /* phase of the installed particle update */
} DelayParticle;   /* r_arg0 in func_800247D8 */

/* Owner-work flag slice referenced by delayed particles; no separate allocation.
 * Delayed particle callbacks mark the owner while they are active. */
typedef struct DelayOwner {
    u8 pad_00[0x52];
    u16 child_activity; /* child-activity flags; each delayed child update sets bit 0x8000 */
} DelayOwner;   /* temp_v1 in func_800247D8 */



#endif
