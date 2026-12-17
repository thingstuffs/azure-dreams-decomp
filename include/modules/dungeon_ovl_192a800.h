#ifndef R108_BANK42_H
#define R108_BANK42_H
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "dungeon/effect/particle/display_copy_records.h"
typedef struct { s16 x,y; } Point;
typedef struct { s16 x; u16 y; } OctantOffset; /* one of the eight 32-unit octant steps in rising_effect_octant_offsets */
/* ABI view of this overlay's packed octant-step table. */
typedef struct { OctantOffset value[8]; } __attribute__((packed)) CoordTable;
typedef struct { u32 word[3]; } __attribute__((packed)) Packed12;
extern const Rect rising_capture_clip_rect, rising_effect_texture_rect;
extern const CoordTable rising_effect_octant_offsets;
extern s16 rising_capture_update_flag;
struct ActorRecord;
void try_lower_actor_level(struct ActorRecord *target, s32 threshold_arg, struct ActorRecord *owner_context);
struct PointRecord; struct EntityRec; struct ObjectPosition;
s32 draw_dimmed_height_effect_points(struct PointRecord *,struct ObjectPosition *);
struct EffectRecord; struct EntityRec;
void raise_effect_toward_terrain_height(struct EffectRecord *,struct ObjectPosition *);
void spawn_rising_effect_under_parent(ObjectNodeHeader *,s16,s32,s16,s16,s16,s16);
s32 random_below_limit(s32);
struct ShuffledSpriteClearBody;
void update_shuffled_rect_clear_effect(struct ShuffledSpriteClearBody *, ObjectPosition *, struct SpriteFrameState *);
struct S_func_8190B2D0_0;
void update_rising_capture_effect(struct S_func_8190B2D0_0 *,void *,struct SpriteFrameState *);
void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);
extern const u8 level_not_decreased_suffix[52];
#endif
