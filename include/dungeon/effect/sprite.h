#ifndef DUNGEON_EFFECT_SPRITE_H
#define DUNGEON_EFFECT_SPRITE_H
struct B22_81893474_EffectState;
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_node.h"

/* Owner and saved angle for the sprite that follows its source node. */
typedef struct OwnerPositionedSpriteBody {
    u8 pad_00[0x8];
    ObjectNodeHeader *owner;
    u8 pad_0C[0x2A];
    s16 angle;
} OwnerPositionedSpriteBody;

/* Pulse state, fade countdown, and phase for the fixed-tile color effect. */
typedef struct FixedTileEffectIfAvailableBody {
    union { s16 s; u16 u; } phase;
    s16 fade_ticks;
    s16 angle;
} FixedTileEffectIfAvailableBody;

/* Timer, duration, and anchor used by the Baloon directional template callbacks. */
typedef struct AnchoredDirectionalObjectBody {
    u8 pad_00[0x96];
    u16 remaining;
    u8 pad_98[0x12];
    u16 duration;
    u8 pad_AC[0x4];
    void *source_position;
} AnchoredDirectionalObjectBody;

/* Orbit and anchor fields shared by the jittered point sequence callbacks. */
typedef struct JitteredPointSequenceBody {
    void *owner;
    u8 pad_04[0x8];
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
    u8 pad_12[0x36];
    u16 stage_ticks;
    u8 pad_4A[0x2];
    u16 stage;
} JitteredPointSequenceBody;

/* Body shared by the ramping-color updater and its four-quad draw callback. */
typedef struct OffsetColorEffectBody {
    void *owner;
    union { u16 u16; s16 s16; u8 u8; } elapsed_ticks;
    s16 unk_06;
    u16 extent;
    s16 max_extent;
    u16 clut;
    u8 brightness;
    u8 pad_0F[0xB9];
} OffsetColorEffectBody;

/* Shared countdown and render fields for jittered shaded point particles. */
typedef struct RandomOffsetEffectObjectBody {
    u8 pad_00[0x8];
    union { void *p; u32 u; } unk_08;
    u8 pad_0C[0x8];
    s16 unk_14;
    u8 pad_16[0x1C];
    s16 brightness;
    u8 pad_34[0x1C];
    s32 unk_50;
    u8 pad_54[0x80];
} RandomOffsetEffectObjectBody;

/* Owner, phase counters, and lifetime for the tinted sprite updater. */
typedef struct OwnerTintedEffectBody {
    void *owner;
    u8 pad_04[0xC];
    s16 elapsed_ticks;
    u8 pad_12[0x2];
    s16 lifetime;
    u8 pad_16[0xB2];
} OwnerTintedEffectBody;

/* The moving spell controller owns the child nodes through both spiral phases. */
typedef struct SpiralEffectController {
    struct ActorRecord *root; /* caster stored by create_actor_spell_effect */
    u16 *flags;
    u8 pad_08;
    u8 kind;
    s16 state;
    s16 pad_0C;
    u16 angle;
    s16 timer;
    s16 pad_12;
    s16 active;
    s16 pad_16;
    ObjectNodeHeader *children[8];
    ObjectPosition saved;
    Fixed1616 target[3];
    u8 pad_5C[12];
    s16 cell_x;
    s16 cell_y;
} SpiralEffectController;

/* Starting point and progression shared by the spiral's two update phases. */
typedef struct ExpandingSpiralBody {
    SpiralEffectController *owner;
    u8 pad_04[2];
    s16 center_x;
    u8 pad_08[2];
    s16 center_y;
    u8 pad_0C[2];
    s16 center_z;
    u8 pad_10[12];
    s16 angle;
    s16 angle_step;
    s16 radius;
    s16 cycle_tick;
    s16 cycle_index;
} ExpandingSpiralBody;
ObjectNodeHeader *create_expanding_spiral_effect(SpiralEffectController *owner, ObjectPosition *position, s16 effect_index);
void update_expanding_spiral_motion(ExpandingSpiralBody *motion, ObjectPosition *position, SpriteFrameState *object);
void update_expanding_spiral_sprite(ExpandingSpiralBody *state, ObjectPosition *position, SpriteFrameState *sprite);

/* Eight-segment grid body shared by its update and surface-render callbacks. */
typedef struct DirectionalGridEffectBody {
    void *unk_00;
    SVECTOR origin;
    s32 color;
    struct {
        s16 unk_00;
        s16 unk_02;
        s16 unk_04;
    } entries[8];
    s16 stage;
    s16 stage_ticks;
} DirectionalGridEffectBody;

/* Position, angle, velocity, and fade phase for radial spiral particles. */
typedef struct RadialEffectBody {
    u8 pad_00[0xC];
    u16 center_x;
    u16 center_y;
    s16 start_z;
    u8 pad_12[0x6];
    u16 angle;
    u8 pad_1A[0x2];
    union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; } unk_1C;
    u8 pad_20[0x8];
    s32 radius_speed;
    u8 pad_2C[0x8];
    s32 radius_accel;
    u8 pad_38[0x14];
    u16 stage;
} RadialEffectBody;

/* Rotating sprite state initialized by create_scaled_rotation_effect. */
typedef struct ScaledRotationEffectBody {
    void *owner;
    u8 pad_04[0xC];
    u16 elapsed_ticks;
    u8 pad_12[0x2];
    s16 lifetime;
    u8 pad_16[0xB2];
} ScaledRotationEffectBody;

/* Body used by the ring-effect update callback. Runtime observations place
 * this object through +0x102; the callback's named fields occupy its prefix. */
typedef struct FollowingColorBlendEffectBody {
    u8 pad_00[0x14];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_1A[0x2];
    s16 spawn_x;
    s16 spawn_y;
    s16 spawn_z;
    u8 pad_22[0xA];
    u16 stage;
    u8 pad_2E[0x2];
    s16 stage_ticks;
    u8 pad_32[0x6];
    s16 ring_index;
    u8 pad_3A[0x2];
    s16 radius_scale;
    u8 pad_3E[0x8A];
} FollowingColorBlendEffectBody;

struct S_800244BC_2;
s32 ground_items_lack_special_pair(void);
void update_effect_countdown(AnchoredDirectionalObjectBody *object, ObjectPosition *output, void *update_arg);
void advance_target_chasing_emitter(void *object, ObjectPosition *position, SpriteFrameState *context);
typedef struct S_func_81886800_1 RadialSequenceBody;
void *create_object_ring_effect(RadialSequenceBody *controller, ObjectPosition *source, s32 unused, ActorRecord *target);
struct POLY_FT4;
void *draw_sprite_effect_quads(u8 *sprite_list, ObjectPosition *position, SpriteFrameState *render_state_addr, u8 *placement, struct POLY_FT4 *packet_buf);
/* Embedded sprite entries selected by the owning actor's animation. */
typedef struct BlockSpriteBody {
    u8 pad_00[2];
    s16 entry_count;
    u16 flags;
    u16 source_id;
    SpriteFrameState entries[3];
    u16 *owner_flags;
} BlockSpriteBody;
void advance_block_sprite_entries(void *block);
struct Inner;
void update_owner_positioned_sprite(OwnerPositionedSpriteBody *body, struct Inner *fields_target, struct Inner *field_c_target);
void add_hp_delta_and_show_popup(ActorRecord *object, s32 unused, ActorRecord *record);







void advance_damped_animated_sprite(void *entry, ObjectPosition *motion, SpriteFrameState *object);
void update_spiral_effect(RadialEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

/* Callback entry points. */
struct LinkedObjectChainBody;
void update_linked_object_chain(struct LinkedObjectChainBody *effect_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in);

/* Integer center copied from the controller to each new particle. */
typedef struct RotatingEffectCenter {
    u16 x;
    u16 y;
    u16 z;
    u16 pad;
} RotatingEffectCenter;

/* State and spawn center for the controller that emits orbiting particles. */
typedef struct RotatingEffectBody {
    s16 phase;
    u16 ticks;
    RotatingEffectCenter center;
} RotatingEffectBody;

typedef struct OrbitingEffectParticleBody {
    u8 pad_00[0xC];
    RotatingEffectCenter origin;
    u8 pad_14[4];
    s16 angle;
    u8 pad_1A[2];
    Fixed1616 radius;
    u8 pad_20[8];
    s32 radius_step;
    u8 pad_2C[0x1C];
    s16 ticks;
    s16 turn_direction;
    s16 phase;
} OrbitingEffectParticleBody;
void update_effect_controller(RotatingEffectBody *controller);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 draw_shaded_textured_cylinder(struct B22_81893474_EffectState *unused_data, MovingPosition *center, s32 unused_value, s16 rotation, s32 height, s16 radius, u8 blend_mode, u8 brightness);

struct EffectColor;
void apply_timed_status_to_target(ActorRecord *target, s32 value, void *record);
void create_falling_fading_sprite(s16 x, s16 y, s16 z);
void create_quad_fragment_effects(void);
void update_mesh_fade_color(void *effect, ObjectPosition *unused, SpriteFrameState *color);
struct AttackSequenceController;
void run_jittered_point_sequence(struct AttackSequenceController *sequence, void *out_position);
void run_radial_sprite_sequence(RadialSequenceBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
struct JitteredBoltSegmentBody;
void update_jittered_effect_points(struct JitteredBoltSegmentBody *effect);
void update_pulsing_actor_color(FixedTileEffectIfAvailableBody *state_data, ObjectPosition *unused, SpriteFrameState *actor_data);
struct IntermediatePointEffectBody;
void update_randomized_intermediate_points(struct IntermediatePointEffectBody *self);

/* The offset particle creator sets its angle, radius, height and paired-trail slot.
 * The installed update ramps the line blend and advances the phase and delay. */
typedef struct GradientLineParticleBody {
    u8 pad_00[0xA];
    u16 phase;
    u8 pad_0c[0xA];
    s16 angle;
    s16 radius;
    u16 delay;
    u16 height_offset;
    u8 pad_1e[4];
    s16 slot;
} GradientLineParticleBody;

s32 queue_shaded_line_chain(GradientLineParticleBody *first_owner, ObjectPosition *first_vertices, SpriteFrameState *first_line);

s32 draw_animated_shaded_lines(void *effect_data, void *unused_render_data);
s32 draw_linked_shaded_tiles(RandomOffsetEffectObjectBody *first_point, void *first_position);
void randomize_counted_sprite_angle(void **object_ref, s32 unused, SpriteFrameState *target);

struct ParticleCleanupEffectBody;
void advance_timed_visual_effect(struct ParticleCleanupEffectBody *state, void *position_arg, void *visual_arg);
void update_tiled_fade_effect(struct ParticleCleanupEffectBody *effect, void *offset_state_arg, void *render_state);

void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle);
void create_random_offset_sprite_effect(s32 effect_param, ObjectPosition *source_pos);
void *spawn_ring_sparks(s16 x, s16 y, s16 z);

void create_radial_effect_controller(s32 objectPayload);

void create_radial_effect_segments(ActorRecord *unused, ObjectPosition *origin, void *render_template, ActorRecord *orientation);

#endif
