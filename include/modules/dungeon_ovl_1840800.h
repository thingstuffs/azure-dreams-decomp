#ifndef DUNGEON_OVL_1840800_H
#define DUNGEON_OVL_1840800_H
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_trail_views.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
struct ObjectNodeHeader *allocate_list_node(s32, void *);
#include "engine/node/registration.h"
s32 get_spell_range(s16);
void run_ground_trail_projectile(GroundTrailSpell *, ObjectPosition *, SpriteFrameState *);
void update_flickering_effect_vertices(GroundTrailParticle *);
s32 draw_jittered_triangle_trails(GroundTrailParticle *);
#endif
