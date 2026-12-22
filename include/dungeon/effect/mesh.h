#ifndef DUNGEON_EFFECT_MESH_H
#define DUNGEON_EFFECT_MESH_H
#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

extern SpritePartTexture mesh_edge_payload_template;

typedef struct MeshEffectOrigin {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
} MeshEffectOrigin;

/* The interpolated line publishes its three 16.16 coordinates to its mesh and sprite effects. */
extern MeshEffectOrigin *effect_position_source;

/* Body of the interpolated line from the placed effect spell to its target: endpoints, the moving origin it publishes,
 * a twelfth of the span per step, and its own phase and tick count. */
typedef struct InterpolatedLineBody {
    PlacedEffectSpellBody *spell;
    s32 x0;
    s32 y0;
    s32 z0;
    u8 pad10[0xC];
    s32 x1;
    s32 y1;
    s32 z1;
    u8 pad28[0xC];
    MeshEffectOrigin origin;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s16 phase;
    s16 elapsed_ticks;
} InterpolatedLineBody;

/* One four-byte coordinate record in the mesh renderer's variable-length tile list. */
typedef struct MeshEffectObjectBody {
    u8 x;
    u8 y;
    u16 height;
} MeshEffectObjectBody;
/* Owner link stored by the vertically-offset sprite effect's updater. */
typedef struct OwnerLinkedSpriteEffectBody {
    PlacedEffectSpellBody *owner;
} OwnerLinkedSpriteEffectBody;
typedef struct TerrainSeekingColoredPointBody {
    /* PAD: Bytes 0x06-0x0F, 0x14-0xB3 keep the body layout. Nothing uses them after the node is cleared. */
    u32 color;
    s16 direction;
    u8 pad_06[0xA];
    s16 intensity;
    s16 divisor;
    u8 pad_14[0xA0];
    s32 z_velocity;
} TerrainSeekingColoredPointBody;
void advance_colored_point_toward_terrain(TerrainSeekingColoredPointBody *point, ObjectPosition *position);
s32 project_colored_point_to_ordering_table(TerrainSeekingColoredPointBody *render_data, ObjectPosition *position);
/* Projectile callback work at node +0x20. The +0x98 sprite template is
 * installed in sprite->source and its +8 byte is alternated during impact. */
typedef struct ProjectileEffect {
    SpellEffectHeader spell;
    u8 pad_0C[0x68];
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 flags;
    s8 travel_ticks;
    u8 pad_7C[2];
    s16 direction;
    u8 pad_80[2];
    s16 timer;
    u8 pad_84[0xC];
    u8 red, green, blue;
    u8 pad_93[3];
    s16 impact_phase;
    SpritePartTexture sprite_data;
    u8 next_tile_x;
    u8 next_tile_y;
} ProjectileEffect;

/* State used by the expanding fade callback and its angle/height creator. */
typedef struct ExpandingFadeEffectBody {
    u8 pad_00[0x4];
    u16 age;
    s16 radius;
    s16 angle;
    u16 height_offset;
    u8 pad_0C[0xF8];
} ExpandingFadeEffectBody;

/* Three 23-entry coordinate arrays followed by the point-cloud lifetime data. */
typedef struct RandomRadialVectorEffectBody {
    s32 color;
    u8 pad_04[0xC];
    s16 intensity;
    s16 divisor;
    s16 point_count;
    s16 point_x[23];
    s16 point_y[23];
    s16 point_z[23];
    u16 spin_rate;
} RandomRadialVectorEffectBody;

void update_projectile_trail_and_hit_effect(ProjectileEffect *effect, ObjectPosition *motion, SpriteFrameState *sprite);

void create_random_radial_vector_effect(s32 radius, s32 initial_value, s16 extent, s32 x, s32 y, s32 z);
void clear_listed_tile_flags(void);
s32 scan_flagged_tiles_along_direction(s16 scan_direction, s32 start_x, s32 start_y);

/* Body of the node create_linked_effect_controller allocates (flags 0x10) for update_delayed_arc_effect: it waits
 * for the spell context, then flies an arc of jittering trail effects from the owner to the anchor's position. */
typedef struct LinkedEffectControllerBody {
    struct ObjectNodeHeader *owner_node; /* the casting actor's node: its sprite and position place the start of the arc */
    struct ObjectNodeHeader *anchor; /* the scene object list anchor node: its position and sprite give the arc's end */
    void *last_node; /* the node the next trail effect links behind: the controller's own node, then each new one */
    u16 *context; /* the spell context word; the arc starts once bit 0x80 is set */
    SpritePartCommand *command;
    ObjectPosition *last_position;
    u8 pad_18[0x10];
    union { s16 s; volatile u16 u; u16 p; } state;
    u8 pad_2A[0x4];
    union { volatile s16 s; s16 u; u16 p; } arc_steps_left;
    u16 delay_ticks;
    u8 pad_32[0x6];
    s16 ground_height;
} LinkedEffectControllerBody;






/* Body of the sprite create_random_angle_sprite_effect spawns (its update is follow_source_then_seek_target): the node
 * it follows, the node whose position it seeks, the context word whose bit 0x80 starts the seek, its phase, the
 * frames left in the seek and the updates done. */
typedef struct FollowSeekSpriteBody {
    struct ObjectNodeHeader *source_node;
    struct ObjectNodeHeader *target_node;
    u16 *spell_context;
    u16 phase;
    s16 frames_left;
    u16 updates;
} FollowSeekSpriteBody;

void follow_source_then_seek_target(FollowSeekSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *visual);
void update_expanding_fade_effect(ExpandingFadeEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Work passed to the target-tint sequence. The elapsed counter advances on
 * entry, phase selects the callback state and timer controls its two waits.
 * create_linked_effect_controller receives the same owner and animation. */
typedef struct TargetTintWork {
    SpellEffectHeader spell;
    u8 pad_0C[8];
    u16 facing;
    u16 elapsed;
    s16 timer;
} TargetTintWork;

void update_directional_actor_effect(TargetTintWork *body);

s16 mark_tiles_beside_direction(s16 direction, s16 origin_x, s16 origin_y);
void mark_tiles_in_view_direction(void);

/* Base address view used by clear_listed_tile_flags; cells start at +0x4000. */
/* Wave body built by the projectile impact (allocate_flagged_object_node(0x212)): its 0x60 levels are the
 * per-row displacement amplitudes, rotation_angle the starting sine phase and phase_step the phase step per
 * strip. Allocating the node clears the body, so a zero wave_axis displaces rows and a nonzero one columns. */
/* View of the wave particle body used by this overlay's update callbacks. */
typedef struct ParticleState {
    s16 phase;
    s16 unk_02; /* fade duration or timed-wave frame, according to installed callback */
    s16 frame;
    u8 pad_06[0x4];
    s16 peak_frame;
    u8 pad_0C[0xE];
    SpritePartTexture anim;
    u8 pad_26[0x2];
    void *parent;
    void *target;
    struct ProjectileSelf *source;
    void *flash_state;
    u8 levels[0x60];
    s16 rotation_angle;
    s16 phase_step;
    s16 wave_axis; /* draw_wave_distorted_sprite: zero displaces rows along X, nonzero columns along Y */
} ParticleState;

#include "shared/resident_resources.h"

/* Callback entry points. */
struct CentralChildEffectState;
s32 draw_linked_sprite_parts_as_quads(struct CentralChildEffectState *payload, ObjectPosition *position, SpriteFrameState *render_state);
struct PointRecord;
s32 queue_projected_mesh_points_and_texture_packets(struct PointRecord *item_data, struct ObjectPosition *coords);
void build_visible_tile_quads(MeshEffectObjectBody *tiles);
void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void transform_sprite_parts_to_quads(struct CentralChildEffectState *payload, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
void render_map_cell_mesh(void);

#include "shared/dungeon_effect_views.h"
void raise_entity_to_ground(PointRecord *point, ObjectPosition *position);

void try_apply_wind_protection(ActorRecord *target, s32 effect_arg, ActorRecord *caster);

void create_interpolated_line_effect(PlacedEffectSpellBody *spell, ObjectPosition *start_pos, ObjectPosition *end_pos);

void append_coordinate_record(s32 x, s32 y, s32 value, s32 store_value);
s16 round_sampled_height_to_cell_boundary(s32 grid_x, s32 grid_y);

/* Spell state for movement toward a target and its delayed attack. */
typedef struct ApproachingImpactSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    u16 direction;
    u16 timer;
    s16 travel_frames;
    s16 child_updates;
} ApproachingImpactSpellBody;
typedef struct RandomAngleSpriteEffectBody {
    ApproachingImpactSpellBody *owner;
    u8 pad_04[0x2];
    s16 elapsed;
    s16 duration;
    u8 pad_0A[0x2];
    s32 initial_z;
} RandomAngleSpriteEffectBody;

typedef struct FivePointOrbitBody {
    ApproachingImpactSpellBody *owner;
    s16 state;
    s16 timer;
    s16 duration;
    s16 angle;
    u16 angle_step;
    s16 scale;
    u16 quad_height;
    s16 blend_mode;
    s16 ground_height;
    Fixed1616 x[5];
    Fixed1616 y[5];
    u8 red;
    u8 green;
    u8 blue;
} FivePointOrbitBody;

void *create_five_point_orbit_effect(struct ApproachingImpactSpellBody *owner, ObjectPosition *origin, s16 ground_height);

/* Each native module importing these text bytes declares them in a header of its own module contract. */
/* Full-screen fade keeps its owning spell active until the countdown ends. */
typedef struct ScreenOverlayFadeBody {
    struct ApproachingImpactSpellBody *owner;
} ScreenOverlayFadeBody;

/* Upper strip displayed while its countdown is active. */
typedef struct StripCountdownBody {
    u16 pad_00;
    u16 counter;
    u8 pad_04[0x6];
    u16 unk_0A;
    u16 unk_0C;
} StripCountdownBody;

typedef struct TravelingSpriteEffectBody {
    s16 state;
    u16 timer;
    u8 pad_04[0x6];
    u16 unk_0A;
    u16 unk_0C;
    u8 pad_0E[0x12];
    SpritePartTexture parts[2]; /* the sprite's part commands (the sprite source points at the first); the strip child fills both */
    ActorRecord *owner;
    ActorRecord *target;
    TravelingSpellBody *parent;
    StripCountdownBody *mask_child;
    struct TravelingSpriteEffectBody *strip_child;
    struct TravelingSpriteEffectBody *pulse_child;
    u8 pad_50[0x2];
    s16 slot_phase[8];
    u16 strip_top;
    u16 slot_offset[8];
} TravelingSpriteEffectBody;

typedef struct StripScreenPoint {
    u16 x;
    s16 y;
} StripScreenPoint __attribute__((packed));

/* Body of the shaded rotating vertex strip (create_particle_burst_effect's node): the interpolated
 * line's spell, the strip's shade type, index and step, and three parallel 30-entry tables, one radius,
 * angle and height per strip point (the strip loop reads entries n+1 and n+7, its opening quad entries 0, 5
 * and 6). */
typedef struct ShadedVertexStripRecord {
    PlacedEffectSpellBody *unk_00; /* update_timed_particle_arrays increments the spell's line_activity */
    s16 type;
    s16 index;
    s16 add;
    s16 radius[30];
    s16 angle[30];
    s16 height[30];
} ShadedVertexStripRecord;

/* Per-update attachment, clipping and directional step work. */
typedef struct TravelingStripWorkspace {
    SVECTOR attachment;
    RECT clip;
    StripScreenPoint destination;
    u8 pad_14[4];
    SignedPair16 direction_steps[8];
} TravelingStripWorkspace;

extern u8 D_8007CCD8[];
extern s32 random_angle_sprite_sources[];
extern s32 wind_protect_text;
void D_80024050(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 D_80024D84(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_800251E8(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_8002548C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern SpritePartCommand arc_trail_part_commands[7];

extern SpritePartCommand player_trail_sprite_commands[];
void D_80025940(InterpolatedLineBody *);

void func_80025508(PlacedEffectSpellBody *, ObjectPosition *);

void expand_fade(ExpandingFadeEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void func_80024770(s32, s32, s32);
void func_800257B8(void);

/* Node callbacks with no C caller: the runtime shows each installed by its creator and called by the node
 * update or draw dispatcher. Declared here so the definitions are checked against one prototype. */
struct ObjectNodeHeader;
void create_particle_burst_effect(struct ObjectNodeHeader *line);
s32 draw_shaded_rotating_vertex_strip(ShadedVertexStripRecord *strip);
void update_timed_movement_sequence(InterpolatedLineBody *entity);

void create_expand_fade_sprite_effect(void);
s32 queue_gouraud_textured_quad(s32 color0, s32 color1, s32 color2, s32 color3);
s32 queue_gouraud_triangle(s32 vertex_color0, s32 vertex_color1, s32 vertex_color2);

#include "shared/object_node.h"
void create_random_angle_sprite_effect(ObjectNodeHeader *object_value, u16 *spell_context);
#endif
