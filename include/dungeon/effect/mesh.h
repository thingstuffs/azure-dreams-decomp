#ifndef DUNGEON_EFFECT_MESH_H
#define DUNGEON_EFFECT_MESH_H
struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/fixed_vector.h"
#include "shared/sprite_frame_state.h"

extern SpritePartTexture mesh_edge_payload_template;

/* The interpolated line publishes its three 16.16 coordinates to its mesh and sprite effects. */
extern FixedVector3 *effect_position_source;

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
    FixedVector3 origin;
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

/* MeshEffectObjectBody.height marks tiles kept in the list without drawing a quad. */
enum MeshTileHeight {
    MESH_TILE_SKIP_HEIGHT = 0x8000, /* Skip rendering this tile but continue to the next coordinate record */
};
/* Body of the sprite that create_owner_offset_sprite_effect makes: the spell whose child_updates it counts up each
 * tick. */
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
s32 project_colored_point_to_ordering_table(TerrainSeekingColoredPointBody *render_data, struct ObjectPosition *position, struct SpriteFrameState *unused_sprite);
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
    /* PAD: Bytes 0x00-0x03 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x4];
    s16 age;
    s16 radius;
    s16 angle;
    u16 height_offset;
} ExpandingFadeEffectBody;

/* A cloud of points that spins and fades: color, intensity and its start value (divisor), point count, three 23-entry
 * coordinate arrays and the spin rate. */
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

void update_deowall_spell(ProjectileEffect *effect, ObjectPosition *motion, SpriteFrameState *sprite);

void create_random_radial_vector_effect(s32 radius, s32 color, s16 intensity, s16 x, s16 y, s16 z);
void clear_listed_tile_flags(void);
s32 mark_fading_tiles_along_direction(s16 scan_direction, s32 start_x, s32 start_y);

/* Body of the node create_delayed_arc_trail allocates (flags 0x10) for update_delayed_arc_effect: it waits
 * for the spell context, then flies an arc of jittering trail effects from the owner to the anchor's position. */
typedef struct LinkedEffectControllerBody {
    struct ObjectNodeHeader *owner_node; /* the casting actor's node: its sprite and position place the start of the arc */
    struct ObjectNodeHeader *anchor; /* the scene object list anchor node: its position and sprite give the arc's end */
    void *last_node; /* the node the next trail effect links behind: the controller's own node, then each new one */
    u16 *context; /* the spell context word; the arc starts once bit 0x80 is set */
    SpritePartCommand *command;
    ObjectPosition *last_position;
    u8 pad_18[0x10];
    s16 state;
    u8 pad_2A[0x4];
    s16 arc_steps_left;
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
    s16 phase;
    s16 frames_left;
    u16 updates;
} FollowSeekSpriteBody;

void follow_source_then_seek_target(FollowSeekSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *visual);
void update_expanding_fade_effect(ExpandingFadeEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);


void update_thunder_blade_spell(TargetTintWork *body);

s16 mark_tiles_beside_direction(s16 direction, s16 origin_x, s16 origin_y);
void mark_tiles_in_view_direction(void);

/* ParticleState.levels holds cyclic strip amplitudes for the distorted sprite. */
enum WaveLevelCount {
    WAVE_LEVEL_COUNT = 0x60, /* Wrap the strip index and fill or adjust every displacement level */
};

/* Wave body built by the projectile impact (allocate_flagged_object_node(0x212)): its 0x60 levels are the per-row
 * displacement amplitudes, rotation_angle the starting sine phase and phase_step the phase step from edge to edge,
 * two of them to a strip. Allocating the node clears the body, so a zero wave_axis displaces rows and a nonzero one
 * columns. */
/* View of the wave particle body used by this overlay's update callbacks. */
typedef struct ParticleState {
    s16 phase;
    s16 unk_02; /* for a wave that expands or fades the number of its frames, for the distorted target the frames so far */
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
    u8 levels[WAVE_LEVEL_COUNT];
    s16 rotation_angle;
    s16 phase_step;
    s16 wave_axis; /* draw_wave_distorted_sprite: zero displaces rows along X, nonzero columns along Y */
} ParticleState;

#include "shared/resident_resources.h"

/* Callback entry points. */
struct CentralChildEffectState;
s32 draw_linked_sprite_parts_as_quads(struct CentralChildEffectState *payload, ObjectPosition *position, SpriteFrameState *render_state);
struct PointRecord;
s32 queue_projected_points_with_additive_blend(struct PointRecord *point, struct ObjectPosition *coords, struct SpriteFrameState *unused_sprite);
void build_visible_tile_quads(MeshEffectObjectBody *tiles, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* Functions and data declared for other files. */
void transform_sprite_parts_to_quads(struct CentralChildEffectState *callback_body, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
void render_map_cell_mesh(void);

#include "shared/dungeon_effect_views.h"
void lower_and_fade_effect_point(PointRecord *point, ObjectPosition *position);

void try_apply_wind_protection(ActorRecord *target, s32 variant, ActorRecord *caster);

void create_interpolated_line_effect(PlacedEffectSpellBody *spell, ObjectPosition *start_pos, ObjectPosition *end_pos);

void append_coordinate_record(s32 x, s32 y, s32 height, s32 fade_with_height);
s16 round_sampled_height_to_cell_boundary(s32 grid_x, s32 grid_y);

/* Spell state for movement toward a target and its delayed attack. */
typedef struct ApproachingImpactSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    s16 direction;
    s16 timer;
    s16 travel_frames;
    s16 child_updates;
} ApproachingImpactSpellBody;
typedef struct RandomAngleSpriteEffectBody {
    ApproachingImpactSpellBody *owner;
    u8 pad_04[0x2];
    s16 elapsed;
    s16 duration;
    u8 pad_0A[0x2];
    s32 base_z;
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

/* Full-screen fade keeps its owning spell active until the countdown ends. */
typedef struct ScreenOverlayFadeBody {
    struct ApproachingImpactSpellBody *owner;
} ScreenOverlayFadeBody;

/* Body of the four objects of the traveling strip spell: the control object, which knows the owner and the target,
 * and the mask, strip and pulse it drives. The mask uses only its timer, which tick_strip_effect_countdown runs down. */
typedef struct TravelingSpriteEffectBody {
    s16 state;
    s16 timer;
    u8 pad_04[0x6];
    u16 reserved_0A; /* these two are cleared at creation and never read */
    u16 reserved_0C;
    u8 pad_0E[0x12];
    SpritePartTexture parts[2]; /* the sprite's part commands (the sprite source points at the first); the strip child fills both */
    ActorRecord *owner;
    ActorRecord *target;
    TravelingSpellBody *parent;
    struct TravelingSpriteEffectBody *mask_child;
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

/* Body of the shaded rotating vertex strip (create_radial_spell_vertex_strip's node): the interpolated
 * line's spell, the strip's shade type, index and step, and three parallel 30-entry tables, one radius,
 * angle and height per strip point (the strip loop reads entries n+1 and n+7, its opening quad entries 0, 5
 * and 6). */
typedef struct ShadedVertexStripRecord {
    PlacedEffectSpellBody *spell; /* advance_rotating_spell_vertex_strip increments the spell's child_updates */
    s16 phase;
    s16 phase_ticks;
    s16 angle_step;
    s16 radius[30];
    s16 angle[30];
    s16 height[30];
} ShadedVertexStripRecord;

/* ShadedVertexStripRecord.phase controls the rotating strip speed, shade and lifetime. */
enum VertexStripPhase {
    VERTEX_STRIP_SPIN_UP = 0, /* Increase rotation speed and brighten for eight ticks */
    VERTEX_STRIP_LONG_HOLD = 1, /* Keep full shade and rotation speed for twelve ticks */
    VERTEX_STRIP_SHORT_HOLD = 2, /* Keep full shade for four more ticks before fading */
    VERTEX_STRIP_FADE_OUT = 3, /* Reduce the shade to black over eight ticks */
    VERTEX_STRIP_REMOVE = 4, /* Mark the strip for removal and stop updating vertices */
};

extern struct SpritePartCommand *random_angle_sprite_sources[];
extern const u8 wind_protect_text[];
void D_80024050(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 D_80024D84(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_800251E8(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_8002548C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern SpritePartCommand arc_trail_part_commands[7];

extern SpritePartCommand player_trail_sprite_commands[];

void func_80025508(PlacedEffectSpellBody *, ObjectPosition *);

void func_800257B8(void);

/* The constructor of the shaded vertex strip, which create_interpolated_line_effect calls directly, and two node
 * callbacks: the strip's draw routine and the interpolated line's update. Declared here so the definitions are checked
 * against one prototype. */
struct ObjectNodeHeader;
void create_radial_spell_vertex_strip(struct ObjectNodeHeader *line);
s32 draw_shaded_rotating_vertex_strip(ShadedVertexStripRecord *strip);
void update_timed_movement_sequence(InterpolatedLineBody *line);

void create_expand_fade_sprite_effect(void);
s32 queue_gouraud_textured_quad(s32 color0, s32 color1, s32 color2, s32 color3);
s32 queue_gouraud_triangle(s32 vertex_color0, s32 vertex_color1, s32 vertex_color2);

#include "shared/object_node.h"
void create_random_angle_sprite_effect(ObjectNodeHeader *source_node, u16 *spell_context);

/* The angle, radius and height arrays in ShadedVertexStripRecord have six points per row. */
enum BandRowLayout {
    BAND_FIRST_ROW_LAST = 5, /* Close the first row with its last point in the opening triangle */
    BAND_ROW_POINTS = 6, /* Points of one row around the band */
    BAND_NEXT_ROW_SECOND = 7, /* Take the next point one row ahead of the current segment */
};

#endif
