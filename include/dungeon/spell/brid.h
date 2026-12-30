#ifndef DUNGEON_SPELL_BRID_H
#define DUNGEON_SPELL_BRID_H
struct ObjectPosition;
struct SpriteFrameState;
#include "engine/scene.h"
#include "engine/node.h"
#include "dungeon/level.h"
#include "dungeon/effect/screen.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "engine/node/registration.h"
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/timed_projectile_entries.h"
void update_brid_spell(TimedSpriteSpellBody *, ObjectPosition *, SpriteFrameState *);
s32 draw_animated_projectile_quads(TimedSpriteSpellBody *, struct ObjectPosition *,
                                   struct SpriteFrameState *unused_sprite);
void move_and_fade_projectile_particle(ProjectileParticle *, ObjectPosition *, SpriteFrameState *);
#endif
