#ifndef DUNGEON_SPELL_NEABRID_H
#define DUNGEON_SPELL_NEABRID_H
#include "dungeon/effect/sprite/fading_entries.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_delay_views.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/slus_callbacks.h"
#include "sdk/rand.h"
#include "dungeon/effect/sprite/landing_entries.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
struct SpriteFrameState;
#include "engine/scene.h"
void update_neabrid_spell(TimedSpellBody *, ObjectPosition *);
void advance_delayed_fading_sprite(DelayParticle *, ObjectPosition *, SpriteFrameState *);
void brighten_accelerate_and_fade_effect(DelayParticle *, ObjectPosition *, SpriteFrameState *);
#endif
