#ifndef DUNGEON_EFFECT_PARTICLE_ROTATING_EFFECT_QUAD_H
#define DUNGEON_EFFECT_PARTICLE_ROTATING_EFFECT_QUAD_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
struct TargetParticleStatusSpellBody;

/* Quad body allocated by the animated target travel effect. */
typedef struct RotatingEffectQuadBody {
    u8 pad_00[0xA];
    s16 radius;
    s16 angle;
    u8 pad_0E[0x2A];
    struct ActorRecord *source_actor;
    u8 pad_3C[8];
    struct ObjectPosition *source_position;
    struct SpriteFrameState *source_sprite;
    struct TargetParticleStatusSpellBody *owner;
    u16 unk_50;
    s16 unk_52;
    u16 unk_54;
    s16 unk_56;
    s16 unk_58;
    s16 unk_5A;
    s16 unk_5C;
    s16 unk_5E;
    u16 unk_60;
    u16 unk_62;
    s16 unk_64;
    s16 unk_66;
} RotatingEffectQuadBody;

#endif
