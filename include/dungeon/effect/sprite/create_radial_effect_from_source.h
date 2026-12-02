#ifndef DUNGEON_OVL_18A6800_H
#define DUNGEON_OVL_18A6800_H
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "modules/dungeon_native_abi.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/sprite.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_types.h"

/* Both positions occupy the node's six 16.16 words. The second triple
 * holds an endpoint when drawing a line and a displacement in the mesh. */
typedef struct LineEndpoints {
    Fixed1616 start[3];
    Fixed1616 end[3];
} LineEndpoints;

/* Eight-byte point copied into the two glow rows and projected from scratch. */
typedef struct GlowPoint {
    u16 x, y, z, pad;
} GlowPoint;

struct Actor; struct Motion;
/* The effect's colour record: three bytes fading toward black. */
typedef struct EffectColor {
    u8 pad_00[12];
    u8 red;
    u8 green;
    u8 blue;
} EffectColor;
ObjectNodeHeader *create_mesh_fade_effect(ObjectPosition *, SpriteFrameState *);
void update_falling_fading_sprite(struct Actor *, ObjectPosition *, SpriteFrameState *);
void *create_offset_particle_emitter(ObjectPosition *, s16, s16, s16, ObjectNodeHeader *);
void update_offset_particle_emitter(struct GradientLineParticleBody *, ObjectPosition *, SpriteFrameState *);
struct RadialQuadWork;
void update_rotating_quad_effect(struct RadialQuadWork *, ObjectPosition *, SpriteFrameState *);
struct RadialQuadPacketSource;
s32 queue_linked_shaded_quads(struct RadialQuadPacketSource *);
extern u16 radial_ring_active_effect_count[];
extern u16 radial_sequence_frame_activity_count;
extern s16 radial_emitter_ring_ready_flag[];
extern s16 radial_glow_quad_count;
#include "dungeon/data.h"
extern u8 D_80026474[];

struct RadialColorEffectBody;
void create_radial_effect_from_source(struct RadialColorEffectBody *, ObjectPosition *);
s32 queue_glow_grid_quads(void);


extern u8 dungeon_magic_reflect_gained_tail_message[9];
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad;
} FragmentGridVertex;

#endif
