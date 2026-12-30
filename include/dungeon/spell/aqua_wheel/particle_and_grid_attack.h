#ifndef DUNGEON_SPELL_AQUA_WHEEL_PARTICLE_AND_GRID_ATTACK_H
#define DUNGEON_SPELL_AQUA_WHEEL_PARTICLE_AND_GRID_ATTACK_H
struct SpriteFrameState;
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"

struct DirectionalGridEffectBody;
struct ObjectPosition;
void update_aqua_wheel_spell(TimedSpellBody *body, struct ObjectPosition *position);
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *emitter);
void animate_sprite_once_marking_spell_alive(FragmentSpawningEffectBody *body, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite);
void update_directional_grid_segments(struct DirectionalGridEffectBody *effect);
#endif
