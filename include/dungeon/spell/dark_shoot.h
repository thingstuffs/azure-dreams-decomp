#ifndef DUNGEON_SPELL_DARK_SHOOT_H
#define DUNGEON_SPELL_DARK_SHOOT_H

struct SpriteFrameState;
struct ObjectPosition;
#include "dungeon/effect/sprite/directional_entries.h"
#include "common.h"
#include "shared/vec3s.h"
#include "dungeon/level/sample_terrain_surface_height.h"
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

struct LitMeshFace *find_impact_surface_polygon(s32, s32, s16);
void create_shrink_and_defeat_effect(struct ObjectNodeHeader *target, ObjectPosition *position);
void project_visible_textured_quad(struct ImpactParticleWork *quad, struct ObjectPosition *position,
                                   struct SpriteFrameState *render_state, s16 depth_bias);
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
    s32 velocity_z;
    u8 pad_54[8];
    s32 accel_z;
} OwnerFollowingWork;

void spawn_randomized_textured_particles(struct OwnerFollowingWork *unused_source, s32 center_x, s16 center_y,
                                         s16 center_z);
/* Retail callers pass promoted scalar words; the callee reads their low halves. */
ObjectNodeHeader *create_impact_chain(s16 x, s16 y, s16 z, s16 angle);
void copy_effect_transform(MATRIX *dst, AnimEntry *src);
void step_entry_index_clamped(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index);
void select_mesh_entry(SpriteFrameState *sprite, s16 entry_index);
void create_impact_particle_at_offset(struct ObjectNodeHeader *, s32, s32, s32, s16, s16, s16, s16, s16, s16);
void update_dark_shoot_spell(ImpactFadeSpell *effect);
#include "engine/node/registration.h"
extern s16 impact_effect_update_flag;
extern ObjectPosition *impact_chain_head_position;

/* The offsets of the nine tiles checked by the first link of the impact chain: its own and the eight around it. */
typedef struct ImpactGrid {
    SignedPair16 points[9];
} ImpactGrid;

/* A particle's own copy of a map face, at offset 0x32 of its work. A LitMeshFace needs a word address, so in its place
 * it would move the copy and every member behind it. */
typedef struct ImpactFaceCopy {
    u16 vertex_indices[4];
    u8 u0, v0;
    u16 clut;
    u8 u1, v1;
    u16 tpage;
    u16 normal_index;
    u8 u2, v2;
    u8 u3, v3;
    u8 group_counts;
    s8 flags;
} ImpactFaceCopy;

/* Pooled particle work of the shrinking and rotating variants. Each update moves the particle by its velocity and adds
 * the acceleration to it (the rotating variant only along Z), steps the animation every second time and counts
 * ticks_left down to removal. */
typedef struct ImpactParticleWork {
    u8 pad_00[0xC];
    SpriteColor colors[4];
    u8 pad_1C[0xC];
    s16 ticks_left;
    s16 anim_ticks;
    s16 axis_or_base_x; /* rotating particles select X or Z, fast shrinking particles store the origin */
    s16 base_y;
    s16 base_z;
    ImpactFaceCopy face; /* rotating particles copy the map face and adjust its texture coordinates */
    Vec3s corners[4];
    u8 pad_62[0x1A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} ImpactParticleWork;

/* Countdown and scale target of the controllers that create_target_scale_pulse and create_shrink_and_defeat_effect make.
 * Both updates scale the sprite of the target; the defeat also needs the target to be an actor. */
typedef struct ScalingImpactBody {
    /* PAD: Bytes 0x00-0x1F, 0x24-0x27 keep the body layout.
     * Nothing uses them after the node is cleared. The defeat's body was observed in play from creation to removal; the
     * pulse's was observed after a direct call of its creator, which nothing in the game is known to call. */
    u8 pad_00[0x20];
    ObjectNodeHeader *scale_target;
    u8 pad_24[4];
    s16 ticks_left;
    s16 initial_ticks; /* written with ticks_left by both creators, never read */
} ScalingImpactBody;

void scale_effect_by_phase(struct ScalingImpactBody *effect);
void update_impact_particle_slow_shrink(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
void update_shrink_and_defeat_effect(struct ScalingImpactBody *, ObjectPosition *);
s32 draw_linked_meshes(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
void update_rotating_ballistic_particle_and_expire(ImpactParticleWork *, struct ObjectPosition *,
                                                   struct SpriteFrameState *);
void update_falling_area_defeat_effect(struct OwnerFollowingWork *, struct ObjectPosition *, struct SpriteFrameState *);
void update_impact_particle_fast_shrink(ImpactParticleWork *, struct ObjectPosition *, struct SpriteFrameState *);
/* One model slot per impact link (include/dungeon/effect/screen/transform_shade_and_queue_model_quads.h). */
extern LauncherAnimationSlot owner_following_chain_sources[];
extern u8 particle_fade_image[];
#endif
