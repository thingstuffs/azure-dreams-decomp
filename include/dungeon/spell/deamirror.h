#ifndef DUNGEON_SPELL_DEAMIRROR_H
#define DUNGEON_SPELL_DEAMIRROR_H
#include "dungeon/effect/travel/create_fading_trail_segment.h"
struct ObjectPosition;
struct ActorRecord;
#include "common.h"
#include "dungeon/effect/travel.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

extern u16 tint_effect_update_count[];
extern s16 tint_effect_live_count;
extern u8 tinted_travel_sprite_data[];
void tint_target_red_and_emit_sparks(BrighteningFollowerEffectBody *, ObjectPosition *);
ObjectNodeHeader *create_target_tint_and_spark_emitter(TrackingEffect *, ObjectPosition *, s16, ActorRecord *);
void update_sprite_every_other_tick(SparkBurstEffectBody *, struct ObjectPosition *, SpriteFrameState *);
ObjectNodeHeader *create_spark_burst_effect(ObjectPosition *);

ObjectNodeHeader *spawn_ring_effects(ObjectPosition *, s16);
struct TravelSpriteEffectBody;
void move_and_fade_effect(struct TravelSpriteEffectBody *, ObjectPosition *, SpriteFrameState *);
struct JitteredSparkEffectBody;
void update_spark_effect(struct JitteredSparkEffectBody *, ObjectPosition *, SpriteFrameState *);
s32 queue_projected_point_primitives(struct JitteredSparkEffectBody *, ObjectPosition *, SpriteFrameState *);
void create_spark_effect(struct ObjectPosition *, s16, s16, s16);
void fade_effect_color_below_eight(void *, struct ObjectPosition *, SpriteFrameState *);
void apply_fire_mirror_unless_reflected(struct ActorRecord *, u8, struct ActorRecord *);
#include "shared/sprite_source.h"
#include "engine/graphics.h"
#endif
