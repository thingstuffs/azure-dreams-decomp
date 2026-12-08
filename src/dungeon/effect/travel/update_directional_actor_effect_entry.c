#include "common.h"

struct EntityRec;
struct ObjectPosition;
struct SpriteFrameState;
extern void update_directional_actor_effect(struct EntityRec *, struct ObjectPosition *, struct SpriteFrameState *);

/* Callback entry for the directional travel effect. */
const void *const D_80024000[1] __attribute__((aligned(4))) = {
    update_directional_actor_effect
};
