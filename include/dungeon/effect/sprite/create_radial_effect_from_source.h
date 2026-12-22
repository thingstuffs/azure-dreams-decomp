#ifndef DUNGEON_OVL_18A6800_H
#define DUNGEON_OVL_18A6800_H
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/sprite.h"
#include "shared/gpu_packets.h"
#include "dungeon/effect/rotating_quad.h"
#include "sdk/libgpu_types.h"
#include "engine/graphics/sprite_scratch.h"

ObjectNodeHeader *create_mesh_fade_effect(ObjectPosition *, SpriteFrameState *);
void *create_offset_particle_emitter(ObjectPosition *, s16, s16, s16, ObjectNodeHeader *);
void update_offset_particle_emitter(struct GradientLineParticleBody *, ObjectPosition *, SpriteFrameState *);

/* Fragment body shared by the creator, rotation update and linked draw.
 * The vertices start at +0x30 here, four bytes earlier than in RotatingFadeQuadBody. */
typedef struct RadialQuadBody {
    u8 pad_00[0x1A];
    s16 frames_left;
    u8 pad_1C[0x14];
    RotatingQuadVertex vertices[4];
    SpriteColor colors[2];
} RadialQuadBody;

void update_rotating_quad_effect(RadialQuadBody *, ObjectPosition *, SpriteFrameState *);
s32 queue_linked_shaded_quads(RadialQuadBody *);
extern u16 radial_ring_active_effect_count[];
extern s16 radial_sequence_frame_activity_count;
extern s16 radial_emitter_ring_ready_flag[];
extern s16 radial_glow_quad_count;
#include "dungeon/data.h"
extern SpriteColor D_80026474; /* the second colour of the radial effect */

/* Body of the node create_object_ring_effect allocates for its target: create_radial_effect_from_source runs it
 * through colour buildup, flicker and fade. */
typedef struct RadialColorEffectBody {
    ActorRecord *target;
    u8 pad4[6];
    s16 state;
    u8 padC[0xC];
    s16 timer;
    u16 ticks;
} RadialColorEffectBody;
void create_radial_effect_from_source(RadialColorEffectBody *, ObjectPosition *);
s32 queue_glow_grid_quads(void);

/* World points of the glow grid: rows of sixteen. */
extern RotatingQuadVertex staged_glow_data[];
/* The row that begins sixteen points into staged_glow_data. */
extern RotatingQuadVertex staged_glow_lower_row_vertices[];


extern u8 dungeon_magic_reflect_gained_tail_message[9];
/* Signed world points in the two glow rows, eight bytes per slot. */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} FragmentGridVertex;

/* These line nodes use the second half of their position for the end point. */
#define RADIAL_LINE_END_X(p) ((p)->velocity_x.w.i)
#define RADIAL_LINE_END_Y(p) ((p)->velocity_y.w.i)
#define RADIAL_LINE_END_Z(p) ((p)->velocity_z.w.i)

#endif
