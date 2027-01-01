#ifndef DUNGEON_ACTOR_MOTION_H
#define DUNGEON_ACTOR_MOTION_H
struct ActorRecord;
struct ActorRecord;
struct TimedSpellBody;
struct ObjectPosition;
struct SpriteFrameState;

#include "shared/fixed_vector.h"
#include "common.h"
#include "shared/dungeon_trail_views.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/callback.h"

typedef struct RisingLandingEffectBody {
    /* PAD: Bytes 0x04-0x3F, 0x44-0x47, 0x4A-0x4B, 0x4E-0x4F keep the body layout. Nothing uses them after the
     * node is cleared. */
    struct TimedSpellBody *owner;
    u8 pad_04[0x3C];
    s16 cell_u; /* corner of a 32-pixel texture cell, stepped with the timer by the homing trail; never read */
    s16 cell_v;
    u8 pad_44[4];
    u16 timer;
    u8 pad_4A[2];
    u16 state;
} RisingLandingEffectBody;

void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);
s32 apply_healing_or_begin_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  u8 *direction_frames);
void begin_carried_actor_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_volcano_rock_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void update_player_frog_attack(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                               ActorRecord *actor);

void update_salaman_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_rising_landing_effect(RisingLandingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor);
void settle_frog_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

s32 update_carried_actor(struct ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                         ActorRecord *actor);

s32 update_actor_movement_to_tile(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
void walk_actor_to_tile_and_reset_height(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);

/* Creators initialize eight 8-byte trail samples at work +0x24; callbacks
 * consume the first seven. */
typedef struct ActorTrailWork {
    /* 0x00 */ FixedVector3 *target;
    /* 0x04 */ ActorRecord *owner;
    /* 0x08 */ ObjectNodeHeader *follow;
    /* 0x0C */ FixedVector3 position;
    /* 0x18 */ FixedVector3 destination;
    /* 0x24 */ DungeonVertex history[8];
    /* 0x64 */ s16 state, timer;
    /* 0x68 */ u16 ticks;
    /* 0x6A */ s16 brightness;
    u8 pad_6C[2];
    /* 0x6E */ s16 shade_offset;
} ActorTrailWork;

enum FusionTrailState { FUSION_TRAIL_MOVE = 0, FUSION_TRAIL_SETTLE = 1 };

/* Body of a piece of the linked graphic chain, laid out like ActorTrailWork up to the shade offset: here the target is the
 * position record of the source object. update_position_history_and_shading reads neither target nor owner. */
typedef struct LinkedGraphicTrailBody {
    /* 0x00 */ ObjectPosition *target;
    /* 0x04 */ ActorRecord *owner;
    /* 0x08 */ ObjectNodeHeader *follow;
    /* 0x0C */ FixedVector3 position;
    /* 0x18 */ FixedVector3 previous;
    /* 0x24 */ DungeonVertex history[8];
    /* 0x64 */ s16 state, timer;
    /* 0x68 */ u16 ticks;
    /* 0x6A */ s16 brightness;
    u8 pad_6C[2];
    /* 0x6E */ s16 shade_offset;
    u8 pad_70[2];
    /* 0x72 */ s16 effect_option;
} LinkedGraphicTrailBody;

ObjectNodeHeader *create_six_trailing_effects(s16 x, s16 y, s16 z, SpriteFrameState *source_sprite);

void update_actor_commands_and_facing(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                      ActorRecord *actor_data);

s32 update_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

extern ActorActionHandler actor_brightness_callbacks[];
extern ActorActionHandler actor_facing_callbacks[];

/* Linked copies of update_monster_motion_and_facing. */
void update_entity_facing_motion_and_ground(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void update_monster_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);

#endif
