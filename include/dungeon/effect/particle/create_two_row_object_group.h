#ifndef DUNGEON_ENGINE_PARTICLE_EFFECTS_H
#define DUNGEON_ENGINE_PARTICLE_EFFECTS_H
#include "dungeon/effect/particle/vertex_transform.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

/* Spawned by spawn_scattered_timed_objects and advanced by its node callback. */
typedef struct ScatteredTimedEffectBody {
    /* PAD: Bytes 0x00-0x0F, 0x12-0x47, 0x4A-0x4B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x10];
    s16 spawner_z;
    u8 pad_12[0x36];
    u16 ticks_left;
    u8 pad_4A[0x2];
    s16 phase;
} ScatteredTimedEffectBody;

#include "engine/scene.h"

/* create_two_effect_groups makes two groups of four jittering copies of a sprite at a position. */

struct SpriteFrameState;
void create_two_effect_groups(ObjectPosition *position, struct SpriteFrameState *source_visual, ActorRecord *actor,
                              s16 lifetime);

#endif
