#ifndef DUNGEON_OVL_1954800_H
#define DUNGEON_OVL_1954800_H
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
    s16 unk_0C;
    u16 particle_flags;
    s16 unk_10;
    s16 unk_12;
    u16 unk_14;
} FallingParticleFieldSpellBody;

void random_particle_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct FallingParticleEffectBody;
s32 draw_gradient_line_chain(struct FallingParticleEffectBody *body);

/* Spawns a timed particle effect, processes its midpoint target, and marks completion. */


typedef struct FallingParticleEffectBody {
    FallingParticleFieldSpellBody *owner;
    u8 pad_04[0x8];
    SVECTOR tail; /* far end of the streak draw_gradient_line_chain projects */
    u8 pad_14[0x8];
    UFixed1616 pos_x;
    UFixed1616 pos_y;
    Fixed1616 pos_z;
    Fixed1616 unk_28;
    u8 pad_2C[0x4];
    Fixed1616 unk_30;
    u8 pad_34[0x14];
    s16 unk_48;
    u8 pad_4A[0x2];
    s16 unk_4C;
} FallingParticleEffectBody;   /* particle node body passed to drop_particle_to_terrain_and_spawn_impact */

/* Body of the impact node a falling particle leaves on the ground: the owner whose flags the node's update callback sets. */
typedef struct FallingParticleImpactBody {
    void *owner;
} FallingParticleImpactBody;



#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/sprite/rising_entries.h"

/* Updates effect motion and spawns an impact effect on reaching the surface. */



ObjectNodeHeader *allocate_list_node(s32, void *);
#include "engine/node/registration.h"
s32 decrement_flagged_item_parameters(ActorRecord *actor);
void update_random_particle_field(FallingParticleFieldSpellBody *self, ObjectPosition *position);
void drop_particle_to_terrain_and_spawn_impact(FallingParticleEffectBody *effect);
#endif
