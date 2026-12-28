#ifndef TOWN_MINIGAME_BRIEF_RANDOM_PARTICLE_BODY_H
#define TOWN_MINIGAME_BRIEF_RANDOM_PARTICLE_BODY_H

#include "common.h"

/* create_brief_randomized_particle stores the timer in a node body and
 * installs advance_particle_until_timeout, which counts it down and removes the node. */
typedef struct BriefRandomParticleBody {
    /* PAD: Bytes 0x00-0x0D keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0xE];
    s16 ticks_left;
} BriefRandomParticleBody;

#endif
