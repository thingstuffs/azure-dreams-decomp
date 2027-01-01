#ifndef DUNGEON_SPELL_DEMIRROR_H
#define DUNGEON_SPELL_DEMIRROR_H
struct ObjectPosition;
struct SpriteFrameState;
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/rotating_quad.h"
#include "sdk/libgpu_types.h"
#include "engine/graphics/sprite_scratch.h"

/* Body of the ball that flies from the caster to its target and bursts into a ring there. */
struct RadialSequenceBody {
    /* PAD: Bytes 0x13, 0x1A-0x1D, 0x22-0x27, 0x30-0x57 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u16 target_x;
    u16 target_y;
    s16 target_z;       /* height the ball rises or sinks to */
    u8 draw_flags;      /* bit 2: the sprite node is registered for drawing */
    u8 pad_13[0x1];
    u16 tiles_left;     /* new tiles the ball may still enter */
    s16 direction;
    s16 age;            /* turns the bobbing of the flight */
    u8 pad_1A[0x4];
    s8 tile_x;
    s8 tile_y;
    s8 last_tile_x;
    s8 last_tile_y;
    u8 pad_22[0x6];
    ObjectNodeHeader *ring;
    Fixed1616 height;
    u8 pad_30[0x28];
    s16 near_cue_requested; /* requested the cue within four tiles of the target, even if sound was disabled */
};

ObjectNodeHeader *create_mesh_fade_effect(ObjectPosition *, SpriteFrameState *);
ObjectNodeHeader *create_offset_particle_emitter(ObjectPosition *, s16, s16, s16, ObjectNodeHeader *);
void update_offset_particle_emitter(struct GradientLineParticleBody *, ObjectPosition *, SpriteFrameState *);

/* Fragment body shared by the creator, rotation update and linked draw.
 * The vertices start at +0x30 here, four bytes earlier than in RotatingFadeQuadBody. */
typedef struct RadialQuadBody {
    u8 pad_00[0x1A];
    s16 frames_left;
    u8 pad_1C[0x14];
    RotatingQuadVertex vertices[4];
    SpriteColor edge_01, edge_23;
} RadialQuadBody;

void update_rotating_quad_effect(RadialQuadBody *, ObjectPosition *, SpriteFrameState *);
s32 queue_linked_shaded_quads(RadialQuadBody *, struct ObjectPosition *unused_position,
                              struct SpriteFrameState *unused_sprite);
extern u16 radial_ring_active_effect_count[];
extern s16 radial_sequence_frame_activity_count;
extern s16 radial_emitter_ring_ready_flag;
extern s16 radial_glow_quad_count;
#include "dungeon/data.h"
extern SpriteColor radial_effect_secondary_color; /* the second colour of the radial effect */

/* Body of the node create_object_ring_effect allocates for its target: update_radial_color_effect runs it
 * through colour buildup, flicker and fade. create_fading_particle_ring makes the same body; there
 * expire_particle_ring_after_delay only counts the ticks. */
typedef struct RadialColorEffectBody {
    ActorRecord *target;
    u8 pad4[6];
    s16 state;
    u8 padC[0xC];
    s16 timer;
    u16 ticks;
} RadialColorEffectBody;
void update_radial_color_effect(RadialColorEffectBody *, ObjectPosition *);
s32 queue_glow_grid_quads(RadialColorEffectBody *unused_effect, struct ObjectPosition *unused_position,
                          struct SpriteFrameState *unused_sprite);

/* World points of the glow grid: rows of sixteen. */
extern RotatingQuadVertex radial_glow_vertices[];

extern u8 dungeon_magic_reflect_gained_tail_message[9];
/* These line nodes use the second half of their position for the end point. */
#define RADIAL_LINE_END_X(p) ((p)->velocity_x.w.i)
#define RADIAL_LINE_END_Y(p) ((p)->velocity_y.w.i)
#define RADIAL_LINE_END_Z(p) ((p)->velocity_z.w.i)

/* The rows of radial_glow_vertices: two rings of sixteen corners make a band of quads. */
enum GlowGridLayout {
    /* Wrap the next column from 15 to 0 within the same ring when joining or splitting glow quads */
    GLOW_COLUMN_MASK = 0xF,
    GLOW_COLUMN_COUNT = 16, /* Each glow row wraps after 16 columns, with matching vertices 16 entries apart */
    GLOW_ROW_PAIR_SIZE = 32, /* The two edge colors swap every row and repeat after two rows of 16 vertices */
    GLOW_PARENT_SLOT_LIMIT = 0x61, /* Only emitters in slots 0 through 96 can spawn another emitter */
    /* The emitter in slot 111 signals that the ring is ready and releases the waiting emitters */
    GLOW_RING_READY_SLOT = 0x6F,
    GLOW_QUAD_LIMIT = 0x71, /* The grid accepts up to 113 quads, recording each origin in two adjacent rows */
};

#endif
