#ifndef DUNGEON_EFFECT_PARTICLE_H
#define DUNGEON_EFFECT_PARTICLE_H
struct ObjectPosition;
struct SpriteFrameState;
struct ScatterLandingSparksOnGridBody;
struct ColoredLinearParticleBody;
struct LayeredSpritePulseBody;
struct ProjectileBurstImpactBody;
struct ScatteredTimedEffectBody;
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
struct FadingSequenceChildBody;
void fade_timed_quad_vertices(struct FadingSequenceChildBody *fade);
void paralyze_fire_element_target(struct ActorRecord *owner);

struct FadingMotionParticleBody;
void advance_centered_fading_effect(struct FadingMotionParticleBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void create_offset_half_scale_spark(ObjectPosition *source_position, s16 x_offset, s16 y_offset, s16 z_offset);
void update_neabreath_spell(struct ProjectileBurstImpactBody *effect, ObjectPosition *position,
                            SpriteFrameState *sprite);

/* The rows of a ribbon in ribbon_vertices. */
enum RibbonSegmentCount {
    RIBBON_SEGMENT_COUNT = 7, /* Join each successive pair of sample rows to make seven ribbon segments */
    RIBBON_FIRST_SEGMENT = 0, /* Darken the incoming edge of the first span */
    RIBBON_LAST_SEGMENT = 6, /* Darken the outgoing edge of the final span */
    RIBBON_LAST_SAMPLE = 7, /* The far end of the ribbon; the rows between it and row zero are interpolated */
    /* Store eight pairs of endpoints per ribbon, from the head at row zero through row seven */
    RIBBON_SAMPLE_COUNT = 8,
};

/* Each ribbon_vertices sample has one endpoint pair shared by neighboring segments. */
#define RIBBON_EDGE_VERTICES 2 /* Copy this many endpoints per edge and start the far edge after the near pair */

/* Per ribbon, eight samples of two XYZ endpoints. */
extern s16 ribbon_vertices[][RIBBON_SAMPLE_COUNT][RIBBON_EDGE_VERTICES][3];

/* Transient segments emitted by the ribbon updates, consumed by the quad and center-line drawers. */
typedef struct RibbonSegmentBody {
    SpriteColor colors[4];
    u8 pad_10[8];
    u16 ticks_left;
    s16 unk_1A;
    u8 pad_1C[0xC];
    SpritePartTexture texture;
    u8 pad_34[0x40];
    s16 vertices[4][3]; /* near edge in 0 and 1, far edge in 2 and 3 */
} RibbonSegmentBody;
void draw_ribbon_center_lines(RibbonSegmentBody *geometry, ObjectPosition *position, SpriteFrameState *sprite,
                              s32 depth_bias);
void draw_gouraud_textured_ribbon_quad(RibbonSegmentBody *quad, ObjectPosition *position,
                                       SpriteFrameState *render_state, s16 depth_bias);
struct ConvergingFadeBody;
void update_converging_fading_particle(struct ConvergingFadeBody *effect, ObjectPosition *position);
/* Countdown state and texture command for the clipped rotating sprites. */
typedef struct RotatingClippedSpriteBody {
    u8 pad_00[0x18];
    s16 ticks_remaining;
    s16 unk_1A;
    u8 pad_1C[0xC];
    SpritePartTexture part;
} RotatingClippedSpriteBody;

typedef struct TwoRowObjectGroupBody {
    u16 color_phase;
    u16 countdown;
    u16 tpage;
    u16 clut;
    s16 row;
    s16 angle;
    s32 color_step;
    SpriteColor color;
    u8 pad_14[0xC];
    SVECTOR origin;
    SVECTOR points[4];
} TwoRowObjectGroupBody;
void create_two_row_object_group(SVECTOR *origin, s16 palette_index);
void update_rotating_effect_vertices(TwoRowObjectGroupBody *effect_data);
s32 draw_linked_textured_quads(TwoRowObjectGroupBody *first_quad, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);
/* Body of an emitter that flies toward the target and leaves particles behind: a link in the chain of the fire
 * attack, or the single shot that can confuse the target. */
typedef struct DirectionalParticleChainBody {
    s16 state; /* 0: in flight; then the phases at the target */
    s16 timer; /* in flight the ticks left, afterwards the ticks since the phase began */
    u8 pad_04[0x4];
    s16 has_target; /* 0: it flies straight ahead and ends without a hit */
    s16 chain_index; /* place in the chain of the fire attack; the confusion shot has none */
    u8 pad_0C[0x9];
    u8 spell_variant; /* strength of the spell */
    u16 direction; /* facing at launch */
    u8 pad_18[0x14];
    ActorRecord *caster; /* source of the hit */
    ActorRecord *target; /* actor that the spell was launched at, or null */
    u8 pad_34[0x24];
    s32 velocity_x; /* 16.16 step per update, like the next two */
    s32 velocity_y;
    s32 velocity_z;
} DirectionalParticleChainBody;
void update_fire_attack_spark_chain(DirectionalParticleChainBody *effect, ObjectPosition *position);
void update_timed_effect_animation(struct ScatteredTimedEffectBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);

/* Callback body of the directional projectile; child callbacks mark activity
 * at +0x10 while the controller waits to retire. */
typedef struct DirectionalEffectWork {
    SpellEffectHeader spell;
    /* PAD: Bytes 0x0C-0x0F, 0x14-0x4F keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_0C[4];
    s32 child_flags; /* set by the child callbacks through their owner */
    u8 pad_14[0x3C];
    s16 ticks_left;
    s16 frame;
} DirectionalEffectWork;
void update_lobind_spell(struct DirectionalEffectWork *effect, ObjectPosition *position, SpriteFrameState *sprite);

void create_owner_linked_mirrored_sprite(SpellEffectHeader *spell, ObjectPosition *source_position,
                                         SpriteFrameState *source_sprite);

/* Callback entry points. */
void expire_ribbon_segment(RibbonSegmentBody *segment);
void tick_rotating_rect_effect(RotatingClippedSpriteBody *effect, ObjectPosition *unused_position,
                               SpriteFrameState *sprite);
typedef struct ColorCyclingPulseBody {
    u8 pad_00[0x18];
    s16 ticks_remaining;
    u16 total_ticks;
    s16 phase_index;
    u8 pad_1E[0xA];
    SpritePartTexture parts[4]; /* the sprite's four part commands (the sprite source points at the first) */
} ColorCyclingPulseBody;
void create_color_cycling_pulse(ObjectPosition *origin);
void update_color_cycling_pulse(ColorCyclingPulseBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void update_reverse_rotating_clipped_sprite(RotatingClippedSpriteBody *effect, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite);
struct PlayerCenteredSequenceEffectBody;
void update_staged_particle_emitter(struct PlayerCenteredSequenceEffectBody *effect);

typedef struct DirectionalActorEffectBody {
    struct DirectionalEffectWork *owner;
    u8 pad_04[0x8];
    u16 x;
    u16 y;
    s16 z;
    u8 pad_12[0x2E];
    s16 texture_u;
    s16 texture_v;
    s16 texture_u_step;
    s16 texture_v_step;
    s16 frame;
    s16 z_offset;
    s16 state;
    s16 timer;
} DirectionalActorEffectBody;

/* Values of DirectionalActorEffectBody.state. */
enum LobindImpactState {
    /* Reset the timer and frame, set the texture spans and start growing the strips immediately */
    LOBIND_IMPACT_INIT = 0,
    LOBIND_IMPACT_GROW = 1, /* Extend the four strips by 48 units in Z per update until the fourth frame */
    /* Keep cycling the texture at full height and mark the child for removal when the timer reaches 15 */
    LOBIND_IMPACT_WAIT_REMOVE = 2,
};

/* Countdown, owning slot, and source record for a linked display sprite. */
typedef struct FreeSlotDisplayEffectBody {
    /* PAD: The 104 padding bytes (and two at the end) preserve body offsets. Source and traces show no use after the
     * node clear. */
    u8 pad_00[0x2A];
    u16 remaining;
    s16 fade_duration;
    u8 pad_2E[0x4];
    s16 slot_index;
    u8 pad_34[0x2C];
    struct DisplaySpawnerEffectBody *owner; /* the spawner whose slot this display holds */
    u8 pad_64[0xE];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here); its texture corner is
                             * that of the slot's rectangle, 0x40 less in X */
} FreeSlotDisplayEffectBody;

/* Each afterimage spawner tracks one slot per texture rectangle. */
#define AFTERIMAGE_SLOT_COUNT 8 /* Limit the simultaneous copies of the player to the available texture rectangles */

/* Timer, slot flags, source owner, and copied sprite data for the high display updater. */
typedef struct DisplaySpawnerEffectBody {
    u8 pad_00[0x2A];
    s16 timer;
    u8 pad_2C[0x1A];
    s16 slot_flags[AFTERIMAGE_SLOT_COUNT];
    u8 pad_56[0xA];
    SpellEffectHeader *source_owner;
    u8 pad_64[0xE];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
} DisplaySpawnerEffectBody;

/* DisplaySpawnerEffectBody.slot_flags records the use of each afterimage rectangle. */
enum AfterimageSlotState {
    AFTERIMAGE_SLOT_FREE = 0, /* A fading copy has released this rectangle or it has never been used */
    AFTERIMAGE_SLOT_RESERVED = 1, /* The spawner has claimed the rectangle for a player copy */
};

/* The spell owns the sprite command at +0x96. Its tiled fade child signals completion at +0x90. */
typedef struct ParticleCleanupWork {
    /* PAD: Bytes 0x0C-0x77, 0x7C-0x7D, 0x80-0x81, 0x84-0x87, 0x8C-0x8F, 0x92-0x95 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u8 pad_0C[0x6C];
    s16 target_height;
    u8 flags;
    s8 flight_ticks;
    u8 pad_7C[2];
    s16 direction;
    u8 pad_80[2];
    s16 timer;
    u8 pad_84[4];
    s16 initial_ticks;
    s16 ticks_squared;
    u8 pad_8C[4];
    s16 fade_done;
    u8 pad_92[4];
    SpritePartTexture sprite_data;
    s8 next_tile_x;
    s8 next_tile_y;
} ParticleCleanupWork;

/* update_tiled_fade_effect uses this rectangle to place and clip the animated child. update_ladown_spell replaces
 * all four fields of its copy. */
extern struct RECT tiled_fade_sprite_clip_rect;

/* Shared countdown, phase, position toggle, and linked child records for staged effects. */
typedef struct ParticleCleanupEffectBody {
    s16 phase;
    s16 timer;
    u8 pad_04[0x6];
    s16 bob_phase;
    s16 unk_0C;
    u8 pad_0E[0xE];
    s16 frame_delay; /* the animated child steps its frame while this is 0; another value only counts up */
    s16 frame; /* the animated child's frame, 0-7: it steps the part's texture corner */
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
    ActorRecord *owner;
    ActorRecord *target;
    ParticleCleanupWork *spawner;
    struct ParticleCleanupEffectBody *still_child;
    struct ParticleCleanupEffectBody *animated_child;
    struct ParticleCleanupEffectBody *bobbing_child;
} ParticleCleanupEffectBody;

/* ParticleCleanupEffectBody.bob_phase selects the next vertical step. */
enum BobPhase {
    BOB_NEXT_UP = 0, /* Move the sprite up two world units and switch to the downward step */
    BOB_NEXT_DOWN = 1, /* Move the sprite down two world units and switch to the upward step */
};

/* Indexed parent state and segment shape used by the animated ribbon updater. */
typedef struct EightPartTexturedRibbonBody {
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_03[0x0F];
    u16 phase;
    u8 pad_14[0x4];
    s16 ticks_remaining;
    s16 action_timer; /* of the actor when the ribbon is made; copied, not read */
    s16 segment_index;
    s16 frame_counter;
    u8 pad_20[0x4];
    ObjectPosition *view_reference_position; /* stored, not read */
    u8 pad_28[0x34];
    s32 side_step_x;
    s32 side_step_y;
    u8 pad_64[0x10];
    u16 vertices[4][3]; /* x, y, z of the corners: [0] and [1] start the last row of the ribbon, [2] and [3] its first */
} EightPartTexturedRibbonBody;

/* Body of one rippling screen patch the growing target spell leaves on its target: update_labind_spell creates it,
 * registers draw_rippled_screen_strips on it and installs ramp_screen_ripple_brightness. The brightness starts at
 * -64 and rises by 8 a tick up to 0x50, then falls to eight times the countdown (from 40) over its last 8 ticks. */
typedef struct GrowingTargetRipple {
    TimedSpellBody *spell;
    SVECTOR position;
    s32 brightness; /* the strips are drawn in grey of this level while it is positive */
    s16 ticks_left;
    s16 unk_12; /* set to 1 by the creator, read by neither callback */
} GrowingTargetRipple;

/* Node body of a sprite with a life of a few ticks that holds its own texture command: the particles of the
 * Loblind spell turn and fade, those of the item that Barong uses grow and shrink. */
typedef struct TimedEffectBody {
    u8 pad_00[2];
    s16 ticks_left; /* the sprite goes at zero, or when it leaves the screen */
    u8 pad_04[0x1C];
    SpritePartTexture image_data; /* the texture command that the sprite draws */
} TimedEffectBody;

#include "shared/dungeon_effect_views.h"
struct JitteredGroupEffectBody;
struct FadingProjectileSpellBody;
struct TimedSpellBody;
void update_jittered_effect_modes(struct JitteredGroupEffectBody *body, ObjectPosition *position,
                                  SpriteFrameState *sprite);
s32 draw_linked_points_by_brightness(PointRecord *first_point, struct ObjectPosition *first_position,
                                     struct SpriteFrameState *unused_sprite);
void fade_linked_display_sprite(struct FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);
struct JitteringFivePointEffect;
void fade_packed_object_color_to_zero(struct JitteringFivePointEffect *object);
void fade_tinted_display_sprite(struct FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);
void update_noarise_spell(struct FadingProjectileSpellBody *action, ObjectPosition *motion_arg);
void update_labind_spell(struct TimedSpellBody *effect_state, struct ObjectPosition *motion);
struct ScatteredObjectSpawnerBody;
void spawn_scattered_timed_objects(struct ScatteredObjectSpawnerBody *owner, ObjectPosition *position);
void update_animated_textured_ribbon(EightPartTexturedRibbonBody *effect, ObjectPosition *origin,
                                     SpriteFrameState *sprite);
void update_flickering_layer_sprite(struct LayeredSpritePulseBody *effect_data, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
void tick_colored_linear_effect(struct ColoredLinearParticleBody *effect, ObjectPosition *motion);
void update_landing_particle_fade(struct ScatterLandingSparksOnGridBody *body, ObjectPosition *position,
                                  SpriteFrameState *sprite);

struct ObjectNodeHeader;
void create_forward_layered_sprite_pulse(s32 unused_phase, ActorRecord *unused_target_state);
void create_layered_sprite_pulse(ObjectPosition *origin);
void create_random_velocity_child_effect(struct ObjectNodeHeader *parent, s32 color, s16 lifetime, s16 offset_x,
                                         s16 offset_y, s16 offset_z);
void create_short_lived_child_particle(struct ObjectNodeHeader *parent, s16 effect_param, s32 launch_color,
                                       s16 offset_x, s16 offset_y, s16 offset_z, s32 motion_z);
void create_short_lived_colored_particle(struct ObjectNodeHeader *source, s16 effect_param, s32 launch_color,
                                         s16 offset_x, s16 offset_y, s16 offset_z, s32 velocity_z);
void create_ballistic_landing_particle(struct ObjectNodeHeader *source, s16 effect_param, s32 launch_color,
                                       s16 offset_x, s16 offset_y, s16 offset_z, s32 velocity_z);
void create_short_lived_red_spark(struct ObjectNodeHeader *source, s16 direction, s32 unused, s16 offset_x,
                                  s16 offset_y, s16 offset_z, s32 velocity_z);
void update_ladown_spell(ParticleCleanupWork *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Lifetime and original position for a short-lived red spark. */
typedef struct ShortLivedRedSparkBody {
    /* PAD: Bytes 0x00-0x13, 0x16-0x31, 0x36-0x41 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x14];
    s16 direction; /* the slot of JitteredCountdownParticleBody.direction; the one caller passes 0 and nothing reads it */
    u8 pad_16[0x1C];
    s16 ticks_remaining;
    s16 total_ticks;
    u8 pad_36[0xC];
    u16 origin_x;
    u16 origin_y;
    u16 origin_z;
} ShortLivedRedSparkBody;
void tick_linear_effect_with_double_refresh(ShortLivedRedSparkBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite);

/* The ticks left and the whole lifetime of a layered sprite pulse, which dim its color, and the color channel it shows
 * brighter. */
typedef struct LayeredSpritePulseBody {
    /* PAD: Bytes 0x00-0x17 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x18];
    s16 ticks_remaining;
    s16 total_ticks;
    s16 bright_channel;
} LayeredSpritePulseBody;

void clear_struck_flags_except_player(void);
void shrink_and_defeat_actors_at_tile(struct ActorRecord *actor, s32 x, s32 y, s16 upper_bound, s16 lower_bound);

/* A ribbon emitter's countdown, target and moving endpoints. */
typedef struct TargetedRibbonBody {
    u8 pad_00[0x12];
    s16 phase;
    u8 pad_14[4];
    s16 ticks_left;
    s16 unk_1A;
    s16 ribbon_index;
    s16 phase_ticks;
    u8 pad_20[4];
    ObjectPosition *target;
    u8 pad_28[0x34];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
    s16 vertices[4][3];
} TargetedRibbonBody;

/* TargetedRibbonBody.phase controls motion and particle spacing. */
enum TargetedRibbonPhase {
    TARGETED_RIBBON_START = 0, /* Start the ribbon. A targeted trail slows and emits three particles per step */
    TARGETED_RIBBON_STRIKE = 1, /* Accelerate toward the target, emit ten particles per step and trigger the hit */
};

void create_ribbon_head_sprite(TargetedRibbonBody *ribbon, ObjectPosition *origin, SpriteFrameState *unused_sprite);

void create_terrain_seeking_point_effect(struct ObjectNodeHeader *source_obj, s32 direction, s32 color, s16 intensity,
                                         s16 x_offset, s16 y_offset, s16 z_offset);
struct TexturedSparkSphereBody;
void draw_textured_sphere_mesh(struct TexturedSparkSphereBody *mesh, ObjectPosition *position, SpriteFrameState *sprite,
                               u16 depth_bias);
struct RotatingEffectQuadBody;
void project_textured_quad_or_callback(struct RotatingEffectQuadBody *quad, ObjectPosition *position,
                                       SpriteFrameState *sprite, s16 depth_bias);
struct TargetParticleStatusSpellBody;
void update_dewall_spell(struct TargetParticleStatusSpellBody *effect, ObjectPosition *position,
                         SpriteFrameState *sprite);
void create_eight_part_textured_ribbon(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                       ObjectPosition *effect_position);
typedef struct ViperTrailWave {
    s16 amplitude;
    s16 phase;
    s16 phase_step;
} ViperTrailWave;

/* Endpoint, texture and fading color shared by the Viper trail callbacks. */
typedef struct ViperTrailBody {
    /* The new node starts as zeros, so the origin is 0; update_viper_attack writes the size,
     * and draw_fading_linked_quads takes its texture coordinates from both. */
    GpuRectBuffer texture;
    s16 x0;
    s16 y0;
    s16 z0;
    s16 pad_0E;
    s16 x1;
    s16 y1;
    s16 z1;
    s16 pad_16;
    s32 color;
    s32 color_step;
    ViperTrailWave vertical;
    ViperTrailWave horizontal;
    s16 facing;
    s16 width;
    s16 height;
    u16 tpage;
    u16 clut;
    s16 segment_count;
} ViperTrailBody;
void fade_and_expire_viper_trail(ViperTrailBody *trail);
s32 draw_fading_linked_quads(ViperTrailBody *body, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite);

void create_scattered_sprite_spawner(ObjectPosition *source_pos, s16 ticks_left);

/* Body of the coloured particle emitter the colored-effect creators make (each image's copy of the creator stores
 * the node it follows, the colour and the lifetime): the callbacks increment age and decrement lifetime. */
typedef struct TimedParticleEmitter {
    struct ActorRecord *source; /* read for its species, whose height places a spawned particle. No creator that was
                                 * found sets it, so the released game reads the species at address 0x13 */
    u8 pad_04[0x8];
    s32 color; /* the colour its particles take */
    u8 pad_10[0x6];
    s16 age;
    u8 pad_18[6];
    s16 lifetime;
    u8 pad_20[4];
    struct ObjectNodeHeader *anchor; /* node the emitter follows; the colored-effect creators store their source here */
    u8 pad_28[0x14];
    u16 offset_x; /* integer offsets from the anchor's position */
    u16 offset_y;
    u16 offset_z;
} TimedParticleEmitter;

void spawn_periodic_source_effect(TimedParticleEmitter *emitter, ObjectPosition *position, SpriteFrameState *sprite);

void emit_parent_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position, SpriteFrameState *sprite);

void spawn_alternating_tick_effects(TimedParticleEmitter *effect, ObjectPosition *origin, SpriteFrameState *sprite);

struct ObjectNodeHeader;
void create_jittered_child_effect(struct ObjectNodeHeader *parent, s32 color, s16 lifetime,
                                  s16 offset_x, s16 offset_y, s16 offset_z);

extern u8 color_cycling_pulse_sprite_sources[48];
extern SpritePartCommand actor_effect_impact_sprite_commands[1];
extern SpritePartTexture moving_effect_sprite_command;
extern SpritePartCommand palette_transition_trail_commands[];
extern s16 impact_chain_value_cleared_at_end;
void update_targeted_ribbon_trail(TargetedRibbonBody *, ObjectPosition *, SpriteFrameState *);
s32 D_80166914(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpritePartTexture tint_particle_display_a_source[];
extern SpritePartTexture tint_particle_display_b_source[];

void create_rotating_clipped_sprite(ObjectPosition *source_pos, s16 variant);
void create_targeted_ribbon_trail(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                  ObjectPosition *target_position, s32 input_color_mode);
void fall_and_fade_quad_point(FallingPointEffectBody *body, ObjectPosition *position);
s32 project_scaled_colored_point(FallingPointEffectBody *body, struct ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite);

void update_nearise_spell(TimedSpellBody *owner, ObjectPosition *position, SpriteFrameState *sprite);

/* Node callbacks with no C caller: the runtime shows each installed by its creator and called by the node
 * update or draw dispatcher. Declared here so the definitions are checked against one prototype. */
struct PointRecord;
void update_eight_frame_animation_effect(ParticleCleanupEffectBody *anim_state, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite);
void update_randomized_motion_and_completion(struct PointRecord *point, ObjectPosition *position,
                                             SpriteFrameState *sprite);

/* Body of a sprite that flies with an acceleration of its own on each axis: the sparks of the fire attack and the
 * parts of a textured impact. It goes when its time is up or when it leaves the screen. */
typedef struct SparkMotionBody {
    u8 pad_00[2];
    s16 remaining_ticks; /* updates left */
    u8 pad_04[0x14];
    s16 anim_mode; /* 0: one animation step per update, 1: anim_count steps, 2: one step every anim_count updates */
    s16 anim_count;
    s16 anim_tick; /* updates since the last step in mode 2 */
    u8 pad_1E[0x3A];
    s32 velocity_x; /* 16.16 step per update, like the next two */
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x; /* added to the velocity on each update, like the next two */
    s32 accel_y;
    s32 accel_z;
} SparkMotionBody;

/* Dungeon effects sample animated strips from a shared four-bit texture page. */
enum EffectStripTexture {
    EFFECT_STRIP_CELL_SPAN = 31, /* Add the inclusive texel span to reach the far edge of a 32-texel cell */
    EFFECT_STRIP_U_ORIGIN = 128, /* The strips stand in the right half of the texture page */
    EFFECT_STRIP_CLUT_X = 160, /* Use this VRAM X coordinate for the strip palette */
};

/* Both layered sprite pulse constructors use this many increasing scales. */
#define SPRITE_PULSE_LAYERS 0x10 /* Try to create this many overlapping sprites of increasing size */

/* create_targeted_ribbon_trail saves input_color_mode as TargetedRibbonBody.ribbon_index. */
enum TargetRibbonColor {
    TARGET_RIBBON_RED = 0, /* Boost red and start the strike with 70 ticks left */
    TARGET_RIBBON_GREEN = 1, /* Boost green and start the strike with 50 ticks left */
    TARGET_RIBBON_BLUE = 2, /* Boost blue and start the strike with 30 ticks left */
};

/* The variant argument of create_rotating_clipped_sprite selects a rotation callback. */
enum ClippedSpriteRotation {
    CLIPPED_SPRITE_INCREASE_ANGLE = 0, /* Add to the sprite's Z angle on each update */
    CLIPPED_SPRITE_DECREASE_ANGLE = 1, /* Subtract from the sprite's Z angle and wrap it around a full turn */
};

#endif
