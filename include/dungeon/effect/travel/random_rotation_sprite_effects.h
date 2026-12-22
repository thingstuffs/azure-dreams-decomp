#ifndef DUNGEON_OVL_18B8824_H
#define DUNGEON_OVL_18B8824_H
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
/* Owner of the launched sprite sequence and its child counter at +0x14. */
typedef struct LaunchedEffectBody {
    /* PAD: Bytes 0x1D-0x97 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    s16 unkC;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 x;
    s16 y;
    s16 z;
    u8 status;
    u8 pad1D[0x7B];
} LaunchedEffectBody;

typedef struct RandomRotationSpriteEffectBody {
    u8 pad_00[0xC];
    LaunchedEffectBody *owner;
    s16 ticks;
    s16 lifetime;
} RandomRotationSpriteEffectBody;
/* Owner link and child counter for the randomized grayscale emitter. */
typedef struct RandomizedGrayscaleEffectBody {
    LaunchedEffectBody *owner;
    u16 ticks;
} RandomizedGrayscaleEffectBody;
/* Owner link and milestone counter for the counted sprite emitter. */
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
extern s16 get_surface_height_at_record(void *);
extern void *create_actor_sprite_at_tile(u8, s16, s16, s16); /* Unprototyped: this call retains its local argument widths */
extern void func_80042640(void *, s32);
extern s32 generate_random_value(void);
void spin_and_expire_particle(RandomRotationSpriteEffectBody *body, ObjectPosition *motion, SpriteFrameState *sprite);
void *create_random_rotation_sprite_effect(LaunchedEffectBody *owner, ObjectPosition *origin, s16 initial_value);
void update_randomized_grayscale_effect(RandomizedGrayscaleEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void *create_tilted_launched_sprite(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void update_counted_sprite_effect(CountedSpriteEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_counted_sprite_effect(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void animate_sprite_once_counting_owner_ticks(SpriteEffectWithDataBody *object_ref, ObjectPosition *unused_position, SpriteFrameState *sprite);
ObjectNodeHeader *create_sprite_effect_with_data(LaunchedEffectBody *owner, ObjectPosition *source_motion);
void advance_launched_effect(LaunchedEffectBody *body, ObjectPosition *motion, SpriteFrameState *part);
#endif
