#include "common.h"

struct DirectionalEffectWork;
struct ObjectPosition;
struct SpriteFrameState;
extern void update_directional_actor_effect(struct DirectionalEffectWork *, struct ObjectPosition *, struct SpriteFrameState *);

/* Callback entry for the directional travel effect. */
void (*const directional_actor_effect_entry_pointer[1])(struct DirectionalEffectWork *, struct ObjectPosition *, struct SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_directional_actor_effect
};
