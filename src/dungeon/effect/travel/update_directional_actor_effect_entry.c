#include "common.h"

struct EntityRec;
struct Row_818E0800_S_818E0800_2;
struct Row_818E0800_S_818E0800_10;
extern void update_directional_actor_effect(struct EntityRec *, struct Row_818E0800_S_818E0800_2 *, struct Row_818E0800_S_818E0800_10 *);

/* Callback entry for the directional travel effect. */
const void *const D_80024000[1] __attribute__((aligned(4))) = {
    update_directional_actor_effect
};
