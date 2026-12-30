#ifndef DUNGEON_SPELL_THUNDER_WAVE_H
#define DUNGEON_SPELL_THUNDER_WAVE_H
struct SpriteFrameState;
struct ObjectPosition;
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "sdk/libgpu.h"
struct SpriteTrailBody;
s32 draw_chained_trail_quads(struct SpriteTrailBody *, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);
#endif
