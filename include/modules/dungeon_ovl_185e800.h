#ifndef DUNGEON_OVL_185E800_H
#define DUNGEON_OVL_185E800_H
#include "dungeon/effect/sprite/fading_entries.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_delay_views.h"
#include "shared/slus_callbacks.h"
#include "sdk/rand.h"
#include "dungeon/effect/sprite/landing_entries.h"
struct ObjectNodeHeader *allocate_list_node(s32, void *);
s32 get_spell_range(s16);
s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
#include "engine/node/registration.h"
void run_delayed_sprite_projectile(DelayedTargetEffect *, ObjectPosition *);
void advance_delayed_fading_sprite(DelayParticle *, ObjectPosition *, SpriteFrameState *);
void brighten_accelerate_and_fade_effect(DelayParticle *, ObjectPosition *, SpriteFrameState *);
#endif
