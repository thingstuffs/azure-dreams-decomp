#ifndef DUNGEON_MONSTER_SABER_H
#define DUNGEON_MONSTER_SABER_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "dungeon/monster/action_effects.h"
#include "dungeon/monster/direction_offset.h"

void update_shrinking_sprite_effect(ReturningSpriteEffect *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);

extern const EffectDirectionOffsets saber_direction_tile_offsets;

/* After breaking obstacles, Saber restores its normal frames and returns to saber_behavior_entry. */
void saber_behavior_entry(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 saber_direction_frames[];
extern u8 saber_sleep_direction_frames[];

void update_saber_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void wait_monster_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void update_saber_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
void update_saber_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_saber_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void walk_monster_to_tile_and_reset_height(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite,
                                           ActorRecord *actor_arg);

void begin_monster_hop_to_tile_from_ground(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                           ActorRecord *actor);

void strike_actors_and_obstacles_on_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height);

void begin_monster_special_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);

extern u8 saber_hop_start_frames[8];

extern u8 saber_break_obstacles_direction_frames[];
extern u8 saber_action_direction_frames[];

void update_saber_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_motion_and_facing_second(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

extern ActorActionHandler saber_callbacks[];

struct ActorRecord *spawn_saber(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void prepare_attack_on_actors_on_tile(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height);
void advance_entity_along_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

struct ObjectPosition;
/* The effect dims as fade_level falls. It expires when the fade ends or the distance along x drops below 16 units. */
typedef struct {
    u8 color[3];
    u8 pad_03;
    SpriteColor out; /* the dimmed shade, copied whole to saved_out */
    u32 saved_out;
    u8 pad_0C[0x26];
    s16 fade_level;
    u8 pad_34[0x2];
    s16 x;
    u8 pad_38[0x8];
    s32 velocity[3];
    s32 acceleration[3];
} FadingApproachEffectBody;

void update_timed_effect_depth_against_owner(TimedActorVisualEffectBody *body, struct ObjectPosition *position,
                                             struct SpriteFrameState *sprite);

#include "shared/object_node.h"
void create_returning_sprite_effect(ObjectNodeHeader *origin, s16 effect_id, s32 color, s16 duration, s16 offset_x,
                                    s16 offset_y, s16 offset_z);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define SABER_STATE_BREAK_OBSTACLES 0x17 /* strong attack on the tile ahead, also breaks walls and rocks */

#endif
