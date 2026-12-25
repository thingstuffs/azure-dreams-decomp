#include "common.h"

struct TimedSpellBody;
struct ObjectPosition;
struct SpriteFrameState;
extern void update_spiraling_paralysis_spell(struct TimedSpellBody *, struct ObjectPosition *, struct SpriteFrameState *);

/* Callback entry for the directional actor effect. */
void (*const timed_directional_effect_entry_pointer[1])(struct TimedSpellBody *, struct ObjectPosition *, struct SpriteFrameState *)
    __attribute__((aligned(4))) = {
    update_spiraling_paralysis_spell
};
