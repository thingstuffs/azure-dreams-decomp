#ifndef DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#define DUNGEON_EFFECT_SPRITE_CALLBACKS_API_H
#include "shared/sprite_frame_state.h"

struct ObjectPosition;
struct SpriteFrameState;
struct OrbitingEffectParticleBody;
void update_orbiting_effect_particle(struct OrbitingEffectParticleBody *effect, struct ObjectPosition *position,
                                     SpriteFrameState *sprite);

struct SpriteDecayState;
void update_damped_effect_motion_and_color(struct SpriteDecayState *particle, struct ObjectPosition *position,
                                           SpriteFrameState *unused_sprite);

#endif
