#ifndef DUNGEON_EFFECT_SPRITE_H
#define DUNGEON_EFFECT_SPRITE_H
struct ObjectPosition;
struct SpriteFrameState;
#include "shared/sprite_part_command.h"
struct OrbitBurstSpell;
#include "common.h"
#include "shared/dungeon_trail_views.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_node.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/sprite/linked_object_chain.h"

/* Flat rectangle queued to clear the region behind a clipped sprite. */
typedef struct SpriteClipFillPacket {
    GpuLinkTag tag;
    u32 command;
    PackedScreenPoint xy;
    s32 size;
} SpriteClipFillPacket;

/* Color words shared by the angled sprite producer, its decay callback and the mesh renderer. */
typedef struct SpriteDecayState {
    SpriteColor initial;
    SpriteColor faded;
    SpriteColor display;
    u8 pad_0C[8];
    u16 angle;
    u8 pad_16[0x1C];
    s16 life;
    s16 initial_life;
} SpriteDecayState;

/* Owner and saved angle for the sprite that follows its source node. */
typedef struct OwnerPositionedSpriteBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x35 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    ObjectNodeHeader *owner;
    u8 pad_0C[0x2A];
    s16 angle;
} OwnerPositionedSpriteBody;

/* Pulse state, fade countdown, and phase for the fixed-tile color effect. */
typedef struct FixedTileEffectIfAvailableBody {
    s16 phase;
    s16 fade_ticks;
    s16 angle;
} FixedTileEffectIfAvailableBody;

/* Timer, duration, and anchor used by the Baloon directional template callbacks. */
typedef struct AnchoredDirectionalObjectBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA9, 0xAC-0xAF keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x96];
    s16 remaining;
    u8 pad_98[0x12];
    u16 duration;
    u8 pad_AC[0x4];
    void *source_position;
} AnchoredDirectionalObjectBody;

/* The bolt and intermediate-point updaters each produce the five points
 * consumed by draw_chained_trail_quads. Only the bolt follows a target. */
typedef struct SpriteTrailBody {
    struct FadingProjectileSpellBody *owner;
    SVECTOR points[5];
    s16 tex_u;
    s16 tex_v;
    u16 tex_width;
    u16 tex_height;
    ActorRecord *target;
    u32 color;
    s16 phase;
    s16 anim_frame;
    u16 tpage;
    u16 clut;
} SpriteTrailBody;

/* Orbit and anchor fields shared by the jittered point sequence callbacks. */
typedef struct JitteredPointSequenceBody {
    /* PAD: The 64 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    struct FadingProjectileSpellBody *owner;
    u8 pad_04[0x8];
    SVECTOR origin;
    u8 pad_14[0x34];
    s16 stage_ticks;
    u8 pad_4A[0x2];
    u16 stage;
} JitteredPointSequenceBody;

/* Each quadrant starts at the bright centre. Positive z runs down. */
enum GlowQuadrant {
    GLOW_LOWER_RIGHT = 0,
    GLOW_LOWER_LEFT = 1,
    GLOW_UPPER_RIGHT = 2,
    GLOW_UPPER_LEFT = 3,
    GLOW_QUADRANTS = 4
};

enum {
    GLOW_PAGE_X = 640,
    GLOW_PAGE_Y = 256,
    GLOW_FRAMES = 4,
    GLOW_V_SHIFT = 3,
    GLOW_WINDOW_Y = 128,
    GLOW_TILE_SIZE = 64,
    GLOW_LAST_TEXEL = GLOW_TILE_SIZE - 1,
    GLOW_FULL_WINDOW = 255
};

/* Body shared by the ramping-color updater and its four-quad draw callback. */
typedef struct OffsetColorEffectBody {
    struct FacingTravelSpell *owner;
    s16 elapsed_ticks;
    s16 reserved_06; /* cleared at creation; never read */
    u16 extent;
    s16 max_extent;
    u16 clut;
    u8 brightness;
} OffsetColorEffectBody;

/* Packed color and fading brightness for the jittered point tile. */
typedef struct JitteredCountdownParticleBody {
    /* PAD: Bytes 0x00-0x07, 0x0C-0x13, 0x16-0x31, 0x34-0x4F, 0x54-0xD3 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x8];
    SpriteColor color;
    u8 pad_0C[0x8];
    s16 direction; /* the spell's direction from the creator; not read by the update or the draw */
    u8 pad_16[0x1C];
    s16 brightness;
    u8 pad_34[0x1C];
    s32 rise_step; /* -0x2000 (16.16, upwards) from the creator; not read by the update or the draw */
    u8 pad_54[0x80];
} JitteredCountdownParticleBody;

void *create_timed_spinning_sprite(FacingTravelSpell *owner, ObjectPosition *origin);

/* Body of the phase-coloured orbiting spark create_phase_colored_effect spawns (its update is
 * update_orbital_motion_effect): the travel spell whose child count the update raises each tick, the updates done
 * and its lifetime, the scratch value of its height and radius, the orbit's scale and its angle. */
typedef struct PhaseColoredOrbitBody {
    FacingTravelSpell *owner;
    s16 elapsed_ticks;
    s16 lifetime;
    s16 wave_offset;
    s16 orbit_scale;
    s16 angle;
} PhaseColoredOrbitBody;

/* The moving child cycles its colors, shrinks, then emits the next effect. */
typedef struct ColorCyclingShrinkEffect {
    FacingTravelSpell *owner;
    u8 pad_04[0xA];
    s16 phase;
    s16 elapsed_ticks;
    s16 color_step;
    s16 duration;
    s16 orbit_angle;
    ActorRecord *target;
} ColorCyclingShrinkEffect;

/* The tinted flash child the color-cycling child spawns: each of its updates adds one to the owner's count of active
 * children and removes itself after three flashes. */
typedef struct ChannelTintedFlashBody {
    FacingTravelSpell *owner;
    s16 flash_count;
    u16 ticks;
    s16 unk_08;
} ChannelTintedFlashBody;

struct ObjectNodeHeader *create_channel_tinted_effect(ColorCyclingShrinkEffect *source, ObjectPosition *transform,
                                                      s16 color_index, s32 z_offset);

/* Owner, phase counters, and lifetime for the tinted sprite updater. */
typedef struct OwnerTintedEffectBody {
    /* PAD: Bytes 0x04-0x0F, 0x12-0x13, 0x16-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    FacingTravelSpell *owner;
    u8 pad_04[0xC];
    s16 elapsed_ticks;
    u8 pad_12[0x2];
    s16 lifetime;
    u8 pad_16[0xB2];
} OwnerTintedEffectBody;

/* The moving spell controller owns the child nodes through both spiral phases. */
typedef struct SpiralEffectController {
    SpellEffectHeader spell;
    s16 pad_0C;
    s16 direction;
    s16 timer;
    s16 pad_12;
    s16 child_updates;
    s16 pad_16;
    ObjectNodeHeader *children[8];
    ObjectPosition saved;
    Fixed1616 target[3];
    u8 pad_5C[12];
    s16 cell_x;
    s16 cell_y;
} SpiralEffectController;

/* Body of the growing spark create_random_offset_sprite_effect spawns beside the expanding spiral: the spiral
 * controller whose active count the spark's update raises each tick. */
typedef struct GrowingSparkBody {
    SpiralEffectController *owner;
} GrowingSparkBody;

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
ObjectNodeHeader *create_expanding_spiral_effect(SpiralEffectController *owner, ObjectPosition *position,
                                                 s16 effect_index);
void update_expanding_spiral_motion(ExpandingSpiralBody *motion, ObjectPosition *position, SpriteFrameState *sprite);
void update_expanding_spiral_sprite(ExpandingSpiralBody *body, ObjectPosition *position, SpriteFrameState *sprite);

/* One of the concentric rings projected by draw_rotated_grid_surface. */
typedef struct GridRing {
    s16 height;
    s16 angle;
    s16 angular_velocity;
} GridRing;

/* Bounds of the concentric rings in DirectionalGridEffectBody.entries. */
enum DirectionalGridRing {
    GRID_INNER_RING = 7, /* The ring at the center, where the loops over the rings start */
    GRID_RING_COUNT = 8, /* Use the number of rings to compute the length of each side */
};

/* Eight-segment grid body shared by its update and surface-render callbacks. */
typedef struct DirectionalGridEffectBody {
    void *spell; /* the spell that made the grid; stored, not read */
    SVECTOR origin;
    s32 color;
    GridRing entries[GRID_RING_COUNT];
    s16 stage;
    s16 stage_ticks;
} DirectionalGridEffectBody;

/* The radial controller copies all eight bytes into each spiral particle. */
typedef struct RadialEffectCenter {
    u16 x;
    u16 y;
    s16 z;
    u8 pad_06[2];
} RadialEffectCenter;

/* Position, angle, velocity, and fade phase for radial spiral particles. */
typedef struct RadialEffectBody {
    u8 pad_00[0xC];
    RadialEffectCenter center;
    u8 pad_14[4];
    u16 angle;
    u8 pad_1A[0x2];
    Fixed1616 radius;
    u8 pad_20[0x8];
    Fixed1616 radius_speed;
    u8 pad_2C[0x8];
    s32 radius_accel;
    u8 pad_38[0x14];
    s16 stage;
} RadialEffectBody;

/* Rotating sprite state initialized by create_scaled_rotation_effect. */
typedef struct ScaledRotationEffectBody {
    /* PAD: Bytes 0x04-0x0F, 0x12-0x13, 0x16-0xC7 keep the body layout. Nothing uses them after the node is cleared. */
    struct DirectedMovementSpell *owner;
    u8 pad_04[0xC];
    s16 elapsed_ticks;
    u8 pad_12[0x2];
    s16 lifetime;
    u8 pad_16[0xB2];
} ScaledRotationEffectBody;
void update_color_cycling_spinning_sprite(ScaledRotationEffectBody *effect, ObjectPosition *position,
                                          SpriteFrameState *sprite);

enum TrailSegmentPhase {
    SEGMENT_REGISTER = 0,
    SEGMENT_MOVE = 1,
    SEGMENT_FADE = 2
};

enum TrailHeadPhase {
    TRAIL_STEER = 0,
    TRAIL_RETURN = 1
};

enum TrailSegmentSettings {
    TRAIL_SPEED = 160,
    TRAIL_TARGET_HEIGHT = 80,
    TRAIL_RETURN_STEPS = 8,
    TRAIL_RING_DROP = 16,
    TRAIL_HEAD_FADE_STEPS = 8,
    TRAIL_LINK_FADE_STEPS = 2,
    TRAIL_LIGHT_STEP = 8,
    TRAIL_RGB_STEP = 0x00080808
};

/* Callback work after the object header. Angles retain both access signs; a segment with no node to follow steers and
 * then reaches the target coordinates over steps updates; the others close a quarter of the gap to their node each
 * update and, once it is marked for removal, fade out over steps updates. */
typedef struct FollowingColorEffect {
    u8 pad_00[8];
    struct ObjectNodeHeader *node;
    SVECTOR rotation;
    s16 target_x, target_y, target_z;
    u8 pad_1A[0x12];
    u16 phase;
    s16 chase_phase;
    s16 steps;
    u8 pad_32[2];
    u16 frame;
    u8 pad_36[2];
    s16 brightness_bias;
    s16 speed;
} FollowingColorEffect;

/* Body used by the ring-effect update callback. Runtime observations place
 * this object through +0x102; the callback's named fields occupy its prefix. */
typedef struct FollowingColorBlendEffectBody {
    /* PAD: The 180 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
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

s16 ground_lacks_hikewne_egg(void);
void follow_source_and_animate_timed_effect(AnchoredDirectionalObjectBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite);
void update_player_attachment_emitter(JitteredPointSequenceBody *body, ObjectPosition *position,
                                      SpriteFrameState *sprite);
typedef struct RadialSequenceBody RadialSequenceBody;
void *create_object_ring_effect(RadialSequenceBody *controller, ObjectPosition *origin, s32 unused,
                                ActorRecord *target);
struct SpriteQuadPacket;
struct SpritePartCommand;
void *draw_sprite_effect_quads(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *parent,
                               struct SpritePartCommand *placement, struct SpriteQuadPacket *packet);
#define BLOCK_SPRITE_RAW_TEXTURE 0x10 /* BlockSpriteBody.entries[].flags: the texture is drawn without the colour, the opposite of SPRITE_SHADE_TEXTURE in the same place */
#define BLOCK_SPRITES_HIDDEN 0x8000 /* BlockSpriteBody.flags: draw_sprite_effect_quads does not put the parts into the ordering table */
/* Embedded sprite entries selected by the owning actor's animation. */
typedef struct BlockSpriteBody {
    u8 pad_00[2];
    s16 entry_count;
    u16 flags;
    u16 source_id;
    SpriteFrameState entries[3];
    u16 *owner_flags;
} BlockSpriteBody;
void update_block_sprite_entries(BlockSpriteBody *block);
void update_owner_positioned_sprite(OwnerPositionedSpriteBody *body, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void add_hp_delta_and_show_popup(ActorRecord *target, s32 unused, ActorRecord *source);

void update_damped_animated_sprite(void *entry, ObjectPosition *position, SpriteFrameState *sprite);
void update_spiral_effect(RadialEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Callback entry points. */
struct LinkedObjectChainBody;
void update_linked_chain_fire_attack(struct LinkedObjectChainBody *effect_in, ObjectPosition *position,
                                     SpriteFrameState *sprite);

/* State and spawn center for the controller that emits orbiting particles. */
typedef struct RotatingEffectBody {
    s16 phase;
    s16 ticks;
    DungeonVertex center;
} RotatingEffectBody;

typedef struct OrbitingEffectParticleBody {
    u8 pad_00[0xC];
    DungeonVertex origin;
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
void update_orbiting_particle_swarm(RotatingEffectBody *controller);

/* Functions and data declared for other files. */
s32 draw_shaded_textured_cylinder(struct OrbitBurstSpell *spell, struct ObjectPosition *center,
                                  struct SpriteFrameState *unused_sprite, s16 rotation, s32 height, s16 radius,
                                  u8 blend_mode, u8 brightness);

void apply_timed_status_to_target(ActorRecord *target, s32 variant, ActorRecord *source);
void create_falling_fading_sprite(s16 x, s16 y, s16 z);

/* Body of the falling, fading sprite: its update counts the lifetime down and retires the node at zero. */
typedef struct FallingFadingSpriteBody {
    /* PAD: Bytes 0x00-0x19 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x1A];
    s16 ticks_left;
} FallingFadingSpriteBody;
void update_falling_fading_sprite(FallingFadingSpriteBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void create_quad_fragment_effects(void);
void update_mesh_fade_color(void *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_thunder_wave_spell(struct FadingProjectileSpellBody *sequence, ObjectPosition *out_position);
void update_demirror_spell(RadialSequenceBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_jittered_effect_points(SpriteTrailBody *effect);
void pulse_and_fade_fixed_tile_effect(FixedTileEffectIfAvailableBody *body, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);
void update_randomized_intermediate_points(SpriteTrailBody *self);

/* The offset particle creator sets its angle, radius, height and paired-trail slot.
 * The installed update ramps the line blend and advances the phase and delay. */
typedef struct GradientLineParticleBody {
    u8 pad_00[0xA];
    s16 phase;
    u8 pad_0c[0xA];
    s16 angle;
    s16 radius;
    s16 delay;
    u16 height_offset;
    u8 pad_1e[4];
    s16 slot;
} GradientLineParticleBody;

/* GradientLineParticleBody.phase controls the growth and withdrawal of each line. */
enum GradientLinePhase {
    GRADIENT_LINE_EXTEND = 0, /* Extend the line, spawn the next eligible segment and signal at the ready slot */
    GRADIENT_LINE_WAIT_RELEASE = 1, /* Wait for the shared release flag before reversing the line weight */
    GRADIENT_LINE_HOLD = 2, /* Hold the reversed line while its delay counts down */
    GRADIENT_LINE_RETRACT = 3, /* Bring the negative weight back to zero and remove the line */
};

s32 queue_shaded_line_chain(GradientLineParticleBody *first_line, ObjectPosition *position, SpriteFrameState *sprite);

s32 draw_animated_shaded_lines(SpiralEffectController *effect, SpriteFrameState *unused_sprite);
s32 draw_linked_shaded_tiles(JitteredCountdownParticleBody *first_point, struct ObjectPosition *first_position,
                             struct SpriteFrameState *unused_sprite);
struct OrbitRingSpell;
void randomize_counted_sprite_angle(struct OrbitRingSpell **object_ref, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);

struct ParticleCleanupEffectBody;
void bob_substitute_sprite_over_target(struct ParticleCleanupEffectBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite);
void update_tiled_fade_effect(struct ParticleCleanupEffectBody *effect, ObjectPosition *position,
                              SpriteFrameState *sprite);
void expire_effect_at_unit_scale(struct ParticleCleanupEffectBody *body, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite);

void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle);
void create_random_offset_sprite_effect(SpiralEffectController *owner, ObjectPosition *source_pos);
void *spawn_screen_copy_ring(s16 x, s16 y, s16 z);

/* Body of the node installed by create_radial_effect_controller. */
typedef struct RadialEffectState {
    s16 state;
    s16 timer;
    RadialEffectCenter center;
    s32 color;
} RadialEffectState;

void create_radial_effect_controller(s32 color);

void create_radial_effect_segments(ActorRecord *unused_body, ObjectPosition *origin, SpriteFrameState *source_sprite,
                                   ActorRecord *actor);

typedef struct LinkedTargetEffectBody {
    SpellEffectHeader spell;
    s16 pad0C;
    s16 direction;
    s16 timer;
    s16 pad12;
    s16 child_updates;
    u8 slots[8];
    u8 pad1E[2];
    ObjectPosition saved;
    ObjectPosition target;
    s16 cell_x;
    s16 cell_y;
} LinkedTargetEffectBody;

typedef struct RadiusDirectionalEffectsBody {
    LinkedTargetEffectBody *owner;
    s16 update_count;
} RadiusDirectionalEffectsBody;

/* Body of a sprite that grows and fades in place through two animations. */
typedef struct RisingReplaySpriteBody {
    LinkedTargetEffectBody *owner;
    u8 replayed;
} RisingReplaySpriteBody;

/* Moving target visual that emits fragments as its sprite grows. */
typedef struct TargetFragmentEmitterBody {
    TimedSpellBody *spell;
    u8 pad_04[0x18];
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
    u8 pad_28[0x18];
    u16 tex_u;
    u16 tex_v;
    u16 tex_width;
    u16 tex_height;
    s16 frame;
    s16 timer;
    s16 phase;
    s16 size; /* height of the square in the world; the quad is as wide on the screen as it is high */
    u16 tpage;
    u16 clut;
} TargetFragmentEmitterBody;

/* TargetFragmentEmitterBody.phase controls the Earth Shaker and Aqua Wheel emitters. */
enum FragmentEmitterPhase {
    FRAGMENT_SETUP = 0, /* Set the texture page, palette, frame and size before approaching the player */
    FRAGMENT_APPROACH = 1, /* Move toward the attachment point in an arc while scattering particles */
    FRAGMENT_TRACK_AND_GROW = 2, /* Grow and follow the attachment while looping the middle frames */
    FRAGMENT_FINAL_BURST = 3, /* Emit the last bursts and remove the emitter on its final frame */
};

/* Two effects of the dungeon each link a routine of this name and use. */
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);

/* Animated child emitted by the target visual. */
typedef struct FragmentSpawningEffectBody {
    /* PAD: Bytes 0x04-0x4B, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    TimedSpellBody *spell;
    u8 pad_04[0x48];
    s16 state;
} FragmentSpawningEffectBody;

void D_80025AC4(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 paired_random_effect_sprite_commands[12];
extern u8 owner_positioned_sprite_ellipse_parameters[12];
extern u8 owner_positioned_sprite_offset_ellipse_parameters[12];

s16 has_ground_item(s32 item_kind, s32 item_id);
s16 has_inventory_item(s32 kind_or_key, s32 item_id);

extern u8 paired_random_effect_sprite_commands[12];
extern u8 owner_positioned_sprite_ellipse_parameters[12];
extern u8 owner_positioned_sprite_offset_ellipse_parameters[12];

struct ObjectNodeHeader *create_offset_color_effect(ColorCyclingShrinkEffect *source_effect, ObjectPosition *origin,
                                                    s16 offset);
void *create_phase_colored_effect(ColorCyclingShrinkEffect *owner, ObjectPosition *source_coords, s16 phase_index,
                                  s32 angle);
void update_ramping_color_effect(struct OffsetColorEffectBody *effect, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite);
s32 draw_four_shaded_quads(struct OffsetColorEffectBody *effect, struct ObjectPosition *position,
                           struct SpriteFrameState *unused_sprite);
void update_color_cycling_shrink_effect(struct ColorCyclingShrinkEffect *effect_arg, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
extern u8 radial_sequence_ellipse_parameters[];
extern SpritePartCommand radial_sequence_sprite_commands[];
extern s16 radial_emitter_target_height;
void update_radial_effect(RadialEffectState *);

extern SpriteSourceEntry falling_fading_sprite_entries[];
extern LinkedSpriteSource linked_object_chain_sprite_sources[];

void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index);
void create_offset_half_scale_sprite(ObjectPosition *base_pos, s16 offset_x, s16 offset_y, s16 offset_z);
void create_damped_directional_projectile(ObjectPosition *position, s16 x_offset, s16 y_offset, s16 z_offset);

void fade_cd_and_reset_spell_selector(void);

s32 unblock_center_or_clear_first_item(void);
void func_80026548(MATRIX *dest, LinkedSpriteFrame *source);
void func_800266D0(SpriteFrameState *sprite, s16 entry_index);

/* Callbacks that the creators of the effect nodes install, and a few helpers that other routines call directly. */
struct RingSparkBody;
struct SentinelSpriteEffectBody;
struct MotionRecord;
void update_damped_motion(struct RingSparkBody *spark, ObjectPosition *motion);
void update_sprite_removing_on_sentinel(struct SentinelSpriteEffectBody *body, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite);
void update_following_color_blend_effect(FollowingColorEffect *body, ObjectPosition *position,
                                         SpriteFrameState *sprite);
void update_growing_sprite_effect(GrowingSparkBody *spark, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_orbital_motion_effect(PhaseColoredOrbitBody *motion, ObjectPosition *position, SpriteFrameState *sprite);
void update_ring_effect(FollowingColorBlendEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
ObjectNodeHeader *create_ring_object_group(s16 center_x, s16 center_y, s16 center_z, s16 radius_scale);
ObjectNodeHeader *create_random_spin_effect(FacingTravelSpell *spell, ObjectPosition *origin);
void update_speed_damped_effect(struct MotionRecord *motion, ObjectPosition *position);
void update_triple_flash_effect(ChannelTintedFlashBody *body, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);

void poison_nearby_actors(s16 center_x, s16 center_y, ActorRecord *source, s32 power);
void build_offset_transform(SVECTOR *angles, s32 offset, VECTOR *output);
void create_owner_positioned_sprite(ObjectNodeHeader *owner, s16 angle);
void build_sprite_frame_matrix(MATRIX *dest, LinkedSpriteFrame *frame);
void set_sprite_animation_entry(SpriteFrameState *sprite, s16 entry_index);
void spawn_paired_random_effects(ObjectNodeHeader *parent, s16 direction, s32 color);

void update_timed_spinning_sprite(struct OwnerTintedEffectBody *effect, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite);

/* Pixel values exchanged by the two fade mask inversion loops. */
#define FADE_MASK_CLEAR 0 /* Invert an empty mask pixel to filled and clear any nonempty pixel */

/* Tile grid and transfer sizes used when inverting the fade mask in VRAM. */
enum FadeMaskTile {
    FADE_TILE_COLUMNS = 4, /* Process every tile column across the mask */
    FADE_TILE_ROWS = 4, /* Process every tile row in each column */
    FADE_TILE_HEIGHT = 21, /* Use the same height for the vertical step and each image transfer */
    FADE_TILE_WIDTH = 24, /* Use the same width for the horizontal step and each image transfer */
    FADE_TILE_PIXELS = 504, /* Invert exactly one tile of 16-bit pixels per transfer */
};

/* Inclusive last particle index in last_particle and its Aqua Wheel counterpart state_count. */
enum FragmentBurstIndex {
    FRAGMENT_NONE = -1, /* Skip spawning until the active phase selects a last particle index */
    FRAGMENT_SPARSE_BURST_LAST = 4, /* Thin the burst on the later growth frames */
    FRAGMENT_FINAL_BURST_LAST = 5, /* Scatter the final group of particles while the emitter expires */
    FRAGMENT_GROW_BURST_LAST = 9, /* Use the larger burst on early frames of the growth loop */
    FRAGMENT_APPROACH_BURST_LAST = 14, /* Emit the largest burst during the approach */
};

/* Animation landmarks for TargetFragmentEmitterBody.frame. */
enum FragmentFrame {
    FRAGMENT_FIRST_FRAME = 0, /* Start the approach on the first texture cell */
    FRAGMENT_LOOP_FIRST = 8, /* Resume the growing animation here when it wraps */
    FRAGMENT_APPROACH_END = 10, /* Start tracking when the emitter finishes the approach arc */
    FRAGMENT_REDUCE_EMISSION = 11, /* Emit fewer particles on the later frames of the growth loop */
    FRAGMENT_LOOP_LAST = 12, /* If the timer has expired, switch to the final burst on this frame */
    FRAGMENT_LOOP_END = 13, /* Wrap to the first loop frame on reaching this exclusive bound */
    FRAGMENT_LAST_FRAME = 15, /* Remove the emitter on this final animation frame */
};

/* Color modulation of the emitter quad in draw_linked_sprite_effect_quads. */
#define FRAGMENT_QUAD_RGB 0x00A0A0A0 /* Brighten all three channels equally on the emitter quad */

/* Magnitude of the signed interpolation weight in the line sprite's depth_bias. */
/* Reach the far endpoint at full scale and negate the weight when the line reverses */
#define GRADIENT_LINE_FULL_BLEND 256

#endif
