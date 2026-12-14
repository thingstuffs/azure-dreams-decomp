#ifndef DUNGEON_EFFECT_PARTICLE_ROTATING_EFFECT_QUAD_H
#define DUNGEON_EFFECT_PARTICLE_ROTATING_EFFECT_QUAD_H

#include "common.h"
#include "shared/sprite_part_command.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct TargetParticleStatusSpellBody;

/* A packed sprite command copied into both the rotating quad and the sphere. */
typedef struct SphereSpriteSource {
    SpritePartCommand command;
} __attribute__((packed)) SphereSpriteSource;

/* Quad body allocated by the animated target travel effect. */
typedef struct RotatingEffectQuadBody {
    u8 pad_00[0xA];
    s16 radius;
    s16 angle;
    u8 pad_0E[0x1E];
    SphereSpriteSource sprite_source;
    struct ActorRecord *source_actor;
    u8 pad_3C[8];
    struct ObjectPosition *source_position;
    struct SpriteFrameState *source_sprite;
    struct TargetParticleStatusSpellBody *owner;
    s16 vertex_x[4];
    s16 vertex_y[4];
    s16 vertex_z[4];
} RotatingEffectQuadBody;

#endif
