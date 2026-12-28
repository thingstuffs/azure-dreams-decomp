#ifndef DUNGEON_OVL_19CC800_H
#define DUNGEON_OVL_19CC800_H
#include "shared/dungeon_effect_views.h"
#include "modules/dungeon_native_abi.h"
#include "shared/animation_views.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/travel/linked_warp_projectile.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "sdk/rand.h"
#include "dungeon/effect/sprite.h"
typedef struct FollowerRecord {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x35 keep the body layout.
     * Nothing uses them after the node is cleared. Observed in a running object, made by a direct call. */
    u8 pad_00[8];
    ObjectNodeHeader *owner;
    u8 pad_0C[42];
    s16 angle;
} FollowerRecord;
extern u16 warp_effect_counters[8];
extern s16 warp_trail_spawn_counter;
extern u8 warp_sprite_entries[12];
extern s32 warp_position_phase;
extern u8 warp_attack_option;
/* Each warp piece is a 16-byte model slot: its animation table is at +0x0C. */
extern LauncherAnimationSlot warp_piece_slots[];

struct EffectColor;
struct EventState;
struct WarpTrailMotion;
struct Position;
struct RenderData;

/* Node +0x10 member: body, separate motion tail, separate render record. */
typedef void (*follower_position_update_fn)(FollowerRecord *, ObjectPosition *, struct RenderData *);

void update_gaia_shoot_spell(struct EventState *event);
struct WarpPhaseEffectBody;
void spawn_warp_trails_then_flash_sprite(struct WarpPhaseEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_warp_phase_effect(ObjectPosition *source_pos, ActorRecord *caster);
void update_warp_trail_sprite(struct WarpTrailMotion *motion, ObjectPosition *position, SpriteFrameState *sprite);
void *spawn_nine_warp_trail_sprites(ObjectPosition *origin);
void advance_effect_motion_and_speed(MotionRecord *motion, ObjectPosition *position);
void spawn_warp_scatter_and_screen_copies(ObjectNodeHeader *parent, s16 effect_param, s32 render_param);
void copy_follower_owner_position_and_color(FollowerRecord *record, ObjectPosition *position, SpriteFrameState *sprite);
void create_warp_follower_sprite(ObjectNodeHeader *owner, s16 angle);
void update_warp_projectile_and_water_hits(LinkedWarpProjectileBody *entity, ObjectPosition *motion, SpriteFrameState *sprite);
void *create_linked_sprite_pieces(s16 x, s16 y, s16 z, s16 heading);
void advance_animation_index_within_bounds(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index);
void set_effect_gte_matrix(MATRIX *base_matrix, ObjectPosition *position, SpriteFrameState *sprite);
void fade_warp_color_by_half(MATRIX *owner, ObjectPosition *unused_position, SpriteFrameState *sprite);
s32 draw_warp_pieces(MATRIX *frame, ObjectPosition *position, SpriteFrameState *sprite);
void *create_fading_copy_effect(MATRIX *source_frame, ObjectPosition *source_position, SpriteFrameState *source_sprite);
struct WavingSegmentEffectBody;
struct SpriteFrameState;
void animate_waving_point_pair_and_fade(struct WavingSegmentEffectBody *body, ObjectPosition *points, struct SpriteFrameState *sprite);
void *create_waving_warp_trail_segment(s16 x, s16 y, s16 z, s16 effect_param);
#include "dungeon/effect/travel.h"
void *spawn_warp_trail_sprites(s16 x, s16 y, s16 z, s16 angle, s16 spawn_actor);
#include "dungeon/effect/mesh_callbacks_api.h"
#endif
