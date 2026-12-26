#ifndef DUNGEON_OVL_19DE800_H
#define DUNGEON_OVL_19DE800_H


struct SpriteFrameState;
struct ObjectPosition;
#include "dungeon/effect/sprite/directional_entries.h"
#include "common.h"
#include "shared/vec3s.h"
#include "dungeon/level/terrain_surface_height_g00351.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/animation_views.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgte.h"
#include "dungeon/effect/motion.h"
extern const SpriteDirectionSteps impact_direction_steps;
struct ImpactParticleWork;

/* Timers and facing selected by the impact spell while spawning particles. */
typedef struct ImpactFadeSpell {
    SpellEffectHeader spell;
    u8 pad_0C[0x10];
    s16 ticks_left;
    u8 pad_1E[6];
    s16 direction;
    u8 pad_26[2];
    s16 elapsed_ticks;
    u16 unk_2A;
} ImpactFadeSpell;

Primitive *find_impact_surface_polygon(s32, s32, s16);
void create_shrinking_entry_particle_effect(struct ObjectNodeHeader *target, ObjectPosition *position);
void project_visible_textured_quad(struct ImpactParticleWork *quad, struct ObjectPosition *position, struct SpriteFrameState *render_state, s16 depth_bias);
/* The leading transform receives the expanded sprite entry for the owner-following effect. */
typedef struct OwnerFollowingWork {
    MATRIX transform;
    ObjectNodeHeader *owner;
    u8 pad_24[8];
    u16 state;
    u8 pad_2E[2];
    u16 move_ticks;
    u16 anim_ticks;
    s16 entry_step;
    u16 spawn_angle; /* the angle its creator spawned it at */
    s16 max_index;
    s16 min_index;
    u8 pad_3C[0x14];
    s32 rise_speed;
    u8 pad_54[8];
    s32 rise_accel;
} OwnerFollowingWork;

void spawn_randomized_textured_particles(struct OwnerFollowingWork *source, s32 center_x, s16 center_y, s16 center_z);
/* Retail callers pass promoted scalar words; the callee reads their low halves. */
ObjectNodeHeader *func_80025CE8(s32, s32, s32, s32);
void copy_effect_transform(MATRIX *dst, AnimEntry *src);
void step_entry_index_clamped(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index);
void select_mesh_entry(SpriteFrameState *sprite, s16 entry_index);
void create_impact_particle_at_offset(struct ObjectNodeHeader *,s32,s32,s32,s16,s16,s16,s16,s16,s16);
void update_dark_shoot_spell(ImpactFadeSpell *effect);
#include "engine/node/registration.h"
extern s16 impact_effect_update_flag;
extern ObjectPosition *impact_chain_head_position;

/* The nine adjacent tiles checked by the first link of the impact chain. */
typedef struct ImpactGrid {
    SignedPair16 points[9];
} ImpactGrid;

/* Pooled particle callback work shared by the shrinking and rotating variants.
 * The constructors seed accelerations at +0x88..+0x90; each update integrates
 * them into velocity, advances sprite animation and decrements the lifetime. */
typedef struct ImpactParticleWork {
    u8 pad_00[0xC];
    SpriteColor colors[4];
    u8 pad_1C[0xC];
    s16 ticks_left;
    s16 anim_ticks;
    s16 axis_or_base_x; /* rotating particles select X or Z, fast shrinking particles store the origin */
    s16 base_y;
    s16 base_z;
    Primitive face; /* rotating particles copy the map face and adjust its texture coordinates */
    Vec3s corners[4];
    u8 pad_62[0x1A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} ImpactParticleWork;

/* Countdown and scale target written by create_scaling_impact_sprite. */
typedef struct ScalingImpactBody {
    /* PAD: Bytes 0x00-0x1F, 0x24-0x27 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[0x20];
    ObjectNodeHeader *scale_target;
    u8 pad_24[4];
    s16 ticks_left;
    s16 initial_ticks;
} ScalingImpactBody;

void scale_effect_by_phase(struct ScalingImpactBody *effect);
void update_impact_particle_slow_shrink(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
/* Countdown and target written by create_shrinking_entry_particle_effect. */
typedef struct ShrinkingEntryEffectBody {
    /* PAD: Bytes 0x00-0x1F, 0x24-0x27 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x20];
    ObjectNodeHeader *target;
    u8 pad_24[4];
    s16 ticks_left;
    s16 initial_ticks; /* written, never read */
} ShrinkingEntryEffectBody;

void shrink_effect_and_spawn_particles(struct ShrinkingEntryEffectBody *, ObjectPosition *);
s32 draw_linked_meshes(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
void advance_rotating_ballistic_particle_and_expire(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
void update_owner_following_effect(struct OwnerFollowingWork *, struct ObjectPosition *, struct SpriteFrameState *);
void update_impact_particle_fast_shrink(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
/* One model slot per impact link (include/dungeon/effect/screen/transform_shade_and_queue_model_quads.h). */
extern LauncherAnimationSlot owner_following_chain_sources[];
extern u8 particle_fade_image[];
#endif
