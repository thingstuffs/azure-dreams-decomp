#ifndef DUNGEON_EFFECT_SHADE_CALLBACKS_API_H
#define DUNGEON_EFFECT_SHADE_CALLBACKS_API_H
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite_callbacks_api.h"

struct EffectObjectGroupsBody;
struct FadingMotionParticleBody;
struct ObjectPosition;
struct RotatingFadeQuadBody;
struct SpriteFrameState;
struct SpriteDecayState;
void damp_rise_and_fade_point(struct SpriteDecayState *effect, ObjectPosition *position);
struct AttachedEffectBody;
void update_attached_effect(struct AttachedEffectBody *effect, struct ObjectPosition *position,
                            SpriteFrameState *sprite);
void update_effect_until_animation_ends(void *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void update_phased_jitter_effect(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void update_rotating_effect_fade(struct RotatingFadeQuadBody *effect, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void update_spinning_radial_group(struct EffectObjectGroupsBody *effect, struct ObjectPosition *position,
                                  SpriteFrameState *sprite);

#endif
