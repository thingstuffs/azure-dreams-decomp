#ifndef DUNGEON_EFFECT_SHADE_CALLBACKS_API_H
#define DUNGEON_EFFECT_SHADE_CALLBACKS_API_H
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"

struct EffectObjectGroupsBody;
struct FadingMotionParticleBody;
struct ObjectPosition;
struct RotatingFadeQuadBody;
struct SpriteFrameState;
struct SpriteDecayState;
void advance_damped_effect_motion_and_color(struct SpriteDecayState *state, ObjectPosition *motion, SpriteFrameState *unused_sprite);
void advance_decaying_effect_state(struct SpriteDecayState *effect, ObjectPosition *position);
struct AttachedEffectBody;
void update_attached_effect(struct AttachedEffectBody *effect, struct ObjectPosition *position_arg, SpriteFrameState *sprite);
void update_effect_until_animation_ends(void *data_after_flags, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void update_phased_jitter_effect(struct FadingMotionParticleBody *effect, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void update_rotating_effect_fade(struct RotatingFadeQuadBody *effect, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void update_staged_effect_fade(struct EffectObjectGroupsBody *effect, struct ObjectPosition *position, SpriteFrameState *sprite);

#endif
