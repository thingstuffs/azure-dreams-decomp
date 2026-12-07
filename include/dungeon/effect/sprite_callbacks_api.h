#ifndef DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#define DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#include "shared/sprite_frame_state.h"

struct ObjectPosition;
struct SpriteFrameState;
struct OrbitingEffectParticleBody;
void update_orbiting_effect_particle(struct OrbitingEffectParticleBody *effect, struct ObjectPosition *motion, SpriteFrameState *primitive_data);

#endif
