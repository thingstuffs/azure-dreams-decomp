#ifndef DUNGEON_SPELL_NOABREATH_H
#define DUNGEON_SPELL_NOABREATH_H
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_trail_views.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
void update_noabreath_spell(TimedSpellBody *, ObjectPosition *, SpriteFrameState *);
void update_flickering_effect_vertices(GroundTrailParticle *);
s32 draw_jittered_triangle_trails(GroundTrailParticle *, struct ObjectPosition *unused_position,
                                  struct SpriteFrameState *unused_sprite);
#endif
