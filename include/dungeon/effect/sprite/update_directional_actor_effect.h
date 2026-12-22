#ifndef DUNGEON_OVL_19A8800_H
#define DUNGEON_OVL_19A8800_H
#include "modules/dungeon_native_abi.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"

struct DirectionalGridEffectBody;
struct ObjectPosition;
void update_fragment_grid_area_strike_spell(TimedTargetHitSpellBody *state, struct ObjectPosition *position);
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *first_item);
void update_effect_and_spawn_fragments(TargetFragmentEmitterBody *object);
void mark_referenced_object_and_update_flags(FragmentSpawningEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_directional_grid_segments(struct DirectionalGridEffectBody *effect);
#endif
