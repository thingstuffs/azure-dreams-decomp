#ifndef DUNGEON_OVL_19A8800_H
#define DUNGEON_OVL_19A8800_H
struct SpriteFrameState;
#include "modules/dungeon_native_abi.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"

struct DirectionalGridEffectBody;
struct ObjectPosition;
void update_aqua_wheel_spell(TimedTargetHitSpellBody *body, struct ObjectPosition *position);
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *obj);
void animate_sprite_once_marking_spell_alive(FragmentSpawningEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_directional_grid_segments(struct DirectionalGridEffectBody *effect);
#endif
