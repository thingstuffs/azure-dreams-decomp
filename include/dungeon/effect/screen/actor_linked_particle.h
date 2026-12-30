#ifndef DUNGEON_EFFECT_SCREEN_ACTOR_LINKED_PARTICLE_H
#define DUNGEON_EFFECT_SCREEN_ACTOR_LINKED_PARTICLE_H
struct ObjectPosition;

struct SpriteFrameState;
#include "common.h"
#include "shared/entity.h"

/* Body of the actor-linked node whose callback fills particle values. */
typedef struct ActorLinkedParticleEffectBody {
    ActorRecord *owner;
    u8 pad_04[6];
    s16 phase;
    u16 facing;
    s16 rotation_tick;
    u8 stop_recycling;
    u8 drawn_count;
    u8 particle_values[0x40]; /* 0 to 31: the age of each particle; 32: the updates so far, which stop at 32 */
} ActorLinkedParticleEffectBody;

s32 draw_particle_effect_primitives(ActorLinkedParticleEffectBody *body, struct ObjectPosition *position,
                                    struct SpriteFrameState *unused_sprite);
void update_actor_linked_particle_effect(ActorLinkedParticleEffectBody *body);

#endif
