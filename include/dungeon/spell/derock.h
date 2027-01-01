#ifndef DUNGEON_SPELL_DEROCK_H
#define DUNGEON_SPELL_DEROCK_H
#include "engine/scene.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/vector.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/system.h"
#include "sdk/abs.h"
#include "sdk/rand.h"
#include "dungeon/system/random.h"
#include "dungeon/actor/position.h"
/* Owner of the launched sprite sequence and its child counter at +0x14. */
typedef struct LaunchedEffectBody {
    /* PAD: Bytes 0x1D-0x97 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    s16 unused_0C;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 tile_x;
    s16 tile_y;
    s16 surface_height;
    u8 spawn_kind;
    u8 pad1D[0x7B];
} LaunchedEffectBody;

typedef struct RandomRotationSpriteEffectBody {
    u8 pad_00[0xC];
    LaunchedEffectBody *owner;
    s16 ticks;
    s16 lifetime;
} RandomRotationSpriteEffectBody;
/* The gray sprite spawned on Derock's eighth arrival tick counts each update both here and on the spell. */
typedef struct RandomizedGrayscaleEffectBody {
    LaunchedEffectBody *owner;
    u16 ticks;
} RandomizedGrayscaleEffectBody;
/* Derock's arrival sprite reports each update to its owner, spawns a tilted sprite on tick 8 and removes itself on
 * tick 16. */
typedef struct CountedSpriteEffectBody {
    LaunchedEffectBody *owner;
    s16 ticks;
} CountedSpriteEffectBody;
/* Parent link stored by the sprite that copies its initial motion data. */
typedef struct SpriteEffectWithDataBody {
    LaunchedEffectBody *owner;
} SpriteEffectWithDataBody;
#include "engine/node/registration.h"
extern SpritePartCommand random_rotation_particle_source[];
#include "shared/sprite_source.h"
extern SpriteSourceEntry randomized_grayscale_effect_sprite_sources[];
extern SpriteSourceEntry counted_sprite_effect_sprite_sources[];
extern u8 sprite_effect_with_data_sprite_sources[];
void spin_and_expire_particle(RandomRotationSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_random_rotation_sprite_effect(LaunchedEffectBody *owner, ObjectPosition *origin, s16 lifetime);
void animate_tilted_launched_sprite(RandomizedGrayscaleEffectBody *body, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
void *create_tilted_launched_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void update_derock_arrival_sprite(CountedSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_derock_arrival_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void animate_sprite_once_counting_owner_ticks(SpriteEffectWithDataBody *object_ref, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite);
ObjectNodeHeader *create_ice_wall_spell_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void update_derock_spell(LaunchedEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
