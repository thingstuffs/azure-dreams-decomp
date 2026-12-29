#ifndef DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#define DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#include "shared/sprite_frame_state.h"

struct ObjectPosition;
struct SpriteFrameState;
struct OrbitingEffectParticleBody;
void update_orbiting_effect_particle(struct OrbitingEffectParticleBody *effect, struct ObjectPosition *motion, SpriteFrameState *sprite);

struct SpriteDecayState;
void advance_damped_effect_motion_and_color(struct SpriteDecayState *particle, struct ObjectPosition *motion, SpriteFrameState *unused_sprite);

#endif
