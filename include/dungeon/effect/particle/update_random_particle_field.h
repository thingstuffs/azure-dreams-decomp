#ifndef DUNGEON_OVL_1954800_H
#define DUNGEON_OVL_1954800_H
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/level/terrain_surface_height_api.h"
#include "common.h"
#include "dungeon/effect/screen.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"

#include "dungeon/item/category.h"


/* Spell state for the falling particle field and its timed attack. */
typedef struct FallingParticleFieldSpellBody {
    SpellEffectHeader spell;
    s16 phase_ticks_left;
    u16 particle_flags;
    s16 center_x;
    s16 center_y;
    u16 center_z;
} FallingParticleFieldSpellBody;

struct FallingParticleEffectBody;
s32 draw_gradient_line_chain(struct FallingParticleEffectBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);


/* FallingParticleEffectBody.phase */
enum FallingParticlePhase {
    FALLING_PARTICLE_BEGIN = 0,
    FALLING_PARTICLE_GROW = 1, /* the head falls, the tail stays */
    FALLING_PARTICLE_FALL = 2,
    FALLING_PARTICLE_LAND = 3, /* the tail follows to the ground */
    FALLING_PARTICLE_END = 0xFF, /* also when there is no floor below */
};

typedef struct FallingParticleEffectBody {
    FallingParticleFieldSpellBody *owner;
    u8 pad_04[0x8];
    SVECTOR tail; /* far end of the streak draw_gradient_line_chain projects */
    u8 pad_14[0x8];
    Fixed1616 pos_x;
    Fixed1616 pos_y;
    Fixed1616 pos_z;
    Fixed1616 velocity_x;
    u8 pad_2C[0x4];
    Fixed1616 velocity_z;
    u8 pad_34[0x14];
    s16 ticks_left;
    u8 pad_4A[0x2];
    s16 phase;
} FallingParticleEffectBody;   /* particle node body passed to drop_particle_to_terrain_and_spawn_impact */

/* Body of the impact node a falling particle leaves on the ground: the owner whose flags the node's update callback sets. */
typedef struct FallingParticleImpactBody {
    void *owner;
} FallingParticleImpactBody;



#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/sprite/rising_entries.h"

/* Updates effect motion and spawns an impact effect on reaching the surface. */



#include "engine/node/allocation.h"
#include "engine/node/registration.h"
s32 rust_metal_weapon_and_shield(ActorRecord *actor);
void update_acid_rain_spell(FallingParticleFieldSpellBody *self, ObjectPosition *position);
void drop_particle_to_terrain_and_spawn_impact(FallingParticleEffectBody *effect);
#endif
