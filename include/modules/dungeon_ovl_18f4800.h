#ifndef DUNGEON_OVL_18F4800_H
#define DUNGEON_OVL_18F4800_H
#include "modules/dungeon_native_abi.h"
#include "shared/entity.h"
typedef struct Packed12 { u8 bytes[12]; } __attribute__((packed)) Packed12;
typedef struct Packed8 { u8 bytes[8]; } __attribute__((packed)) Packed8;
typedef union PackedOffsets {
    struct { s16 x; u16 y; } pairs[8];
    struct { Packed12 first; Packed12 second; Packed8 third; } copy;
    u8 bytes[32];
} __attribute__((packed)) PackedOffsets;
struct ReturningParticleBody;
struct Actor33;
struct Motion33;
struct Render33;
void update_actor_effect_particles_and_cleanup(struct Actor33 *, struct Motion33 *, struct Render33 *);
s32 draw_actor_effect_points(struct ReturningParticleBody *object, ObjectPosition *position);
void accelerate_particle_toward_source(struct ReturningParticleBody *motion, ObjectPosition *position);
void create_accelerating_return_particle(ObjectNodeHeader *, s32, s32, s32, s32, s32, s32);
extern const PackedOffsets dungeon_18f4800_offsets;
extern s16 actor_effect_particle_update_flag[5];
/* Body installed by the timed particle creator. */
typedef struct TimedEffectBody {
    u8 pad_00[2];
    s16 ticks_left;
    u8 pad_04[0x1C];
    Packed12 image_data;
} TimedEffectBody;

typedef struct TimedEffectNode {
    ObjectNodeHeader header;
    TimedEffectBody body;
} TimedEffectNode;

void fade_and_rotate_timed_effect(TimedEffectBody *, ObjectPosition *, SpriteFrameState *);

#endif
