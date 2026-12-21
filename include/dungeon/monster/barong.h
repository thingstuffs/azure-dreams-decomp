#ifndef DUNGEON_MONSTER_BARONG_H
#define DUNGEON_MONSTER_BARONG_H

#include "common.h"
#include "shared/vector.h"
#include "engine/item.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/callback.h"

extern SignedPair16 barong_direction_vectors[8];


/* Body of the scale ramp particle of Barong's item use: update_item_use_action allocates the node, sets
 * the count and installs tick_effect_scale_ramp, which counts it down while it grows and then shrinks the
 * sprite. */
typedef struct BarongScaleRampBody {
    u8 pad_00[0x2];
    u16 count;
    u8 pad_04[0x1C];
    SpritePartTexture sprite_source;
} BarongScaleRampBody;

extern SpritePartTexture barong_item_use_particle_sprite_source;

/* Motion payload of Barong's tossed item node (allocation flags 0x12).
 * The initializer and terrain updater agree on the direction, item bytes,
 * tile coordinates, velocity and vertical acceleration. This is the observed
 * 0x6C-byte body prefix; position and sprite remain separate node records. */
typedef struct TossedItemMotionBody {
    u8 unk_00[0x1C];
    s16 phase;
    s16 settle_started;
    u8 unk_20[4];
    s16 direction;
    s16 settle_frames;
    u8 unk_28[4];
    DungeonItemEntry item;
    u8 unk_30[4];
    void *owner;
    u8 unk_38[0x18];
    s8 cell_x;
    s8 cell_y;
    u8 unk_52[2];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} TossedItemMotionBody;

/* Monster-owned imports; preserve their registered declaration contracts. */
extern u8 barong_direction_frames[];







void update_barong_jump_to_tile(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

/* The terrain test stops each blocked component. Landing starts the final countdown. */
typedef struct BarongGrowingSpriteBody {
    u8 pad_00[0x1A];
    s16 landed;
    u8 pad_1C[0xA];
    u16 life_ticks;
    u16 frame_count;
    u8 pad_2A[0x2A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} BarongGrowingSpriteBody;

void update_motion_and_grow_sprite(BarongGrowingSpriteBody *motion, ObjectPosition *position, SpriteFrameState *sprite);





void advance_barong_attack(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



void advance_arcing_actor_move(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void hop_actor_and_restore_scale(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_timed_hop_and_landing(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

/* Callback entry points. */
struct S_801747F0_1;
void update_tossed_item_motion(TossedItemMotionBody *motion, ObjectPosition *position, SpriteFrameState *object);

void wait_for_barong_activity(ActorRecord *body, ObjectPosition *unused, SpriteFrameState *animation, ActorRecord *actor);

void update_barong_recoil(ActorRecord *action_arg, ObjectPosition *motion_arg, SpriteFrameState *sprite_arg, ActorRecord *entity_arg);

void advance_barong_item_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_in, ActorRecord *actor_in);

void D_801536F4(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 D_80157554[];
extern u8 D_80157574[];
extern u8 D_8015757C[];
void D_801596F4(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 D_8015D554[];
extern u8 D_8015D574[];
extern u8 D_8015D57C[];
extern u8 D_8016F554[];
extern u8 D_8016F574[];
extern u8 D_8016F57C[];
extern u8 D_8017556C[];
extern u8 D_80175584[];
extern u8 D_8017558C[];
extern u8 D_801755B4[];
extern ActorRecord D_80175660;

void D_8016B6F4(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
/* Particle updater and its entry in the spawning image. */
void tick_effect_scale_ramp(BarongScaleRampBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void D_80171030(BarongScaleRampBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void update_barong_motion_and_facing(ActorRecord *, ObjectPosition *, SpriteFrameState *);
void barong_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern ActorActionHandler barong_callbacks[];

void create_randomized_item_object(ActorRecord *owner, ObjectPosition *source_pos, SpriteFrameState *unused, ActorRecord *object);
s32 select_random_replacement_item(DungeonItemEntry *selection, ActorRecord *actor);
#endif
