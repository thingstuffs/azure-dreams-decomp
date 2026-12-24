#ifndef SHARED_DUNGEON_DELAY_VIEWS_H
#define SHARED_DUNGEON_DELAY_VIEWS_H
#include "common.h"
/* One shared game-view inventory for the delayed-effect producers and callbacks. */
struct TimedSpellBody;

/* Delayed-effect work at node +0x20, reserved by allocate_list_node.
 * brighten_accelerate_and_fade_effect advances its brightness, rising and fade phases. */
typedef struct DelayParticle {
    /* PAD: Bytes 0x04-0x47, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    struct TimedSpellBody *owner; /* the spell; every update sets bit 0x8000 of its particle_flags */
    u8 pad_04[0x44];
    s16 timer; /* phase countdown in update ticks; reset to 16 before the rising phase */
    s16 fade_step; /* per-update colour decrement */
    s16 phase; /* phase of the installed particle update */
} DelayParticle;

#endif
