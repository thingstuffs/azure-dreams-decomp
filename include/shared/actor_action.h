#ifndef SHARED_ACTOR_ACTION_H
#define SHARED_ACTOR_ACTION_H
#include "common.h"


/* Callback/action pointer and phase; preserve the sparse 0x9C extent. */
/* Action callback/phase slice borrowed from the pooled actor work.
 * The picket action handler advances the phase and installs the next callback on completion. */
typedef struct ActorActionStateView {
    unsigned char pad_00[0x8C];
    void *next_action; /* actor action callback installed when the current action finishes */
    unsigned char pad_90[0xB];
    unsigned char phase; /* phase selected by the current action handler; incremented as each stage completes */
} ActorActionStateView;

/* Action record used by the directional action handlers; preserve every union path. */
typedef struct ActorActionView {
    unsigned char pad_00[0x8C];
    u8 pad_8C[0x4];
    u8 pad_90[0x4];
    unsigned char pad_94[0x4];
    unsigned short flags;
    unsigned char behavior;
    unsigned char phase;
    unsigned char pad_9C[4];
    short frameParameter;
    unsigned char pad_A2[4];
    unsigned short effectTicks;
    u8 pad_A8[0x4];
    unsigned short effectX;
    unsigned short effectY;
    unsigned short effectZ;
} ActorActionView;

#endif
