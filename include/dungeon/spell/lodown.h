#ifndef DUNGEON_SPELL_LODOWN_H
#define DUNGEON_SPELL_LODOWN_H
struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect/particle/display_copy_records.h"
#include "shared/vector.h"
#include "dungeon/effect/motion.h"
extern const Rect lodown_copy_rect, rising_clear_cell_rect;
extern const UnalignedDirectionSteps rising_effect_octant_offsets; /* the eight 32-unit octant steps */
extern s16 lodown_children_updated;
struct ActorRecord;
void lower_actor_level_unless_reflected(struct ActorRecord *target, s32 threshold_arg,
                                        struct ActorRecord *owner_context);
struct PointRecord;
struct ObjectPosition;
s32 draw_dimmed_height_effect_points(struct PointRecord *, struct ObjectPosition *,
                                     struct SpriteFrameState *unused_sprite);
struct EffectRecord;
void fall_and_fade_capture_point(struct PointRecord *, struct ObjectPosition *);
void spawn_falling_capture_point(ObjectNodeHeader *, s16, s32, s16, s16, s16, s16);
struct ShuffledSpriteClearBody;
void update_shuffled_rect_clear_effect(struct ShuffledSpriteClearBody *, ObjectPosition *, struct SpriteFrameState *);
struct LoDownSpell;
void update_lodown_spell(struct LoDownSpell *effect, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern const u8 level_not_decreased_suffix[52];
#endif
