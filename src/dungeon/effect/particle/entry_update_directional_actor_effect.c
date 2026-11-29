#include "common.h"

extern void update_directional_actor_effect(void);

/* Callback entry for the directional actor effect. */
const void *const D_80024000[1] __attribute__((aligned(4))) = {
    update_directional_actor_effect
};
