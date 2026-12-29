#ifndef DUNGEON_ITEM_EFFECT_H
#define DUNGEON_ITEM_EFFECT_H
/* Prototypes of the functions defined in src/dungeon/item/effect/. */

#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/entity.h"

struct SpriteFrameState;
struct ObjectNodeHeader;

/* Resource passed to the teleport sprite's mesh renderer. */
struct PackedQuadVertex;

typedef struct TeleportMeshFace {
    u8 v0;
    u8 v1;
    u8 v2;
    u8 pad_03[8];
    s8 flags;
} TeleportMeshFace;

typedef struct TeleportMesh {
    struct PackedQuadVertex *vertices;
    u8 pad_04[4];
    TeleportMeshFace *faces;
} TeleportMesh;

extern TeleportMesh orbiting_teleport_mesh;

/* Orbit state and mesh colors initialized by create_orbiting_teleport_effect. */
typedef struct OrbitingTeleportEffectBody {
    u8 pad_00[0x1C];
    ObjectPosition *owner_position;
    struct SpriteFrameState *owner_sprite;
    ActorRecord *owner;
    s16 phase;
    s16 phase_ticks;
    s16 orbit_offset_phase;
    s16 orbit_angle;
    s16 hue;
    s16 shade_offset;
    u8 pad_34[2];
    s16 exit_mode;
} OrbitingTeleportEffectBody;

/* The body initialized by create_timed_paired_particle_emitter and passed to
 * its installed update callback. */
typedef struct PairedParticleEmitterState {
    u8 pad_00[2];
    s16 ticks_left;
    u8 pad_04[0x18];
    ObjectPosition *origin;
    u16 source_x;
    u16 source_y;
    u16 source_z;
    u8 pad_26[2];
    ActorRecord *source_actor;
} PairedParticleEmitterState;

/* The body of an orbiting particle: tick_paired_particle_emitter creates two per tick and
 * animate_orbiting_effect_particle updates it. */
typedef struct OrbitingParticleBody {
    s16 stage;
    s16 ticks_left;
    u8 pad_04[8];
    u16 source_x;
    u16 source_y;
    u16 phase;
    s16 max_radius;
    s16 radius;
    s16 angle;
    s16 flickering;
    u8 pad_1A[2];
    ObjectPosition *orbit_center; /* the emitter source position (create_timed_paired_particle_emitter -> tick_paired_particle_emitter) */
} OrbitingParticleBody;

/* create_linked_actor_fade_effect.c */
struct ObjectNodeHeader *create_return_magic_ascent_effect(struct ObjectNodeHeader *source);

/* create_orbiting_teleport_effect.c */
void *create_orbiting_teleport_effect(ActorRecord *owner, s16 hue, s16 familiar_slot, s16 effect_mode);

/* create_return_magic_effect.c */
void *create_return_magic_effect(struct ActorRecord *actor);

/* create_timed_paired_particle_emitter.c */
void create_timed_paired_particle_emitter(ObjectPosition *origin, s32 center_color, ActorRecord *actor);

/* spawn_radial_particle_burst.c */
void spawn_radial_particle_burst(s16 x, s16 y, s16 z, s16 flags, s32 unused);

/* tick_paired_particle_emitter.c */
void tick_paired_particle_emitter(PairedParticleEmitterState *emitter);

/* Applies the chosen tile's floor height again when its 32 ticks are over. */
typedef struct HeightRestoreTask {
    u8 pad_00[2];
    s16 remaining_ticks;
    s16 tile_x;
    s16 tile_y;
    u16 height;
    u8 pad_0A[2];
    ActorRecord *target;
} HeightRestoreTask;

void tick_height_restore_effect(HeightRestoreTask *task);

/* update_orbiting_teleport_effect.c */
void update_orbiting_teleport_effect(OrbitingTeleportEffectBody *anim, ObjectPosition *position, struct SpriteFrameState *sprite);

extern u8 orbiting_particle_sprite_source[];

extern EffectDirectionOffsets resolved_item_direction_table;

#endif
