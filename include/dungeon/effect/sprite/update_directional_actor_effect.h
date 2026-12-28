#ifndef DUNGEON_OVL_19A8800_H
#define DUNGEON_OVL_19A8800_H
struct SpriteFrameState;
#include "modules/dungeon_native_abi.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"

struct DirectionalGridEffectBody;
struct ObjectPosition;
void update_aqua_wheel_spell(TimedTargetHitSpellBody *state, struct ObjectPosition *position);
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *object);
void animate_sprite_once_marking_spell_alive(FragmentSpawningEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_directional_grid_segments(struct DirectionalGridEffectBody *effect);
#endif
