/* Complete resident-engine cohort contract. Review pending. */
#ifndef DUNGEON_ENGINE_PARTICLE_EFFECTS_H
#define DUNGEON_ENGINE_PARTICLE_EFFECTS_H
#include "dungeon/effect/particle/vertex_transform.h"
#include "common.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

/* Spawned by spawn_scattered_timed_objects and advanced by its node callback. */
typedef struct ScatteredTimedEffectBody {
    /* PAD: Bytes 0x00-0x0F, 0x12-0x47, 0x4A-0x4B keep the body layout. No use after node clearing in source or traces. */
    u8 pad_00[0x10];
    s16 landing_height;
    u8 pad_12[0x36];
    u16 ticks_left;
    u8 pad_4A[0x2];
    s16 phase;
} ScatteredTimedEffectBody;

/* Retail allocator return and flag word; identical to the incoming shared declaration. */
#include "engine/scene.h"

/* Shared packed-vertex projection record. */

struct SpriteFrameState;
void create_two_effect_groups(ObjectPosition *position, struct SpriteFrameState *source_visual, ActorRecord *source_arg, s16 effect_param);

#endif
