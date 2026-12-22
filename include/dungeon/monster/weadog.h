#ifndef DUNGEON_MONSTER_WEADOG_H
#define DUNGEON_MONSTER_WEADOG_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"

extern const SignedPair16 weadog_slot_a_direction_steps[8];
extern const SignedPair16 weadog_slot_c_direction_steps[8];
extern const SignedPair16 weadog_slot_d_direction_steps[8];
extern const SignedPair16 weadog_slot_f_direction_steps[8];
extern const SignedPair16 weadog_slot_g_direction_steps[8];

/* The 0x12 node installed by update_weadog_projectile_attack and advanced by the flight callback. */
typedef struct WeadogFlightBody {
    u8 pad_00[0x2C];
    s16 phase;
    s16 phase_timer;
    u8 pad_30[4];
    s16 direction;
    s16 travel_frames;
    u8 pad_38[8];
    ActorRecord *owner;
    u8 pad_44[0x18];
    s8 spawner_tile_x;
    s8 spawner_tile_y;
    u8 pad_5E[0x0E];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 gravity;
} WeadogFlightBody;



void advance_timed_hop_and_recover(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void advance_timed_sprite_flashing_sequence(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void *spawn_weadog_actor(s16 spawn_flags, s16 attr_a, s16 attr_b, s32 attr_c);
void create_random_color_offset_effect(struct ObjectNodeHeader *parent, s16 initial_14, s32 unused, s16 initial_32, s16 offset_x, s16 offset_y, s16 offset_z);
void update_actor_targeted_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


/* The flight callbacks use the velocity high halves as landing targets. */
void update_flight_landing_and_fall(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite);
void update_weadog_item_throw(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *animation);
void advance_item_flight_to_floor(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite);

void finish_weadog_fade_in(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *unused_actor);

extern SpritePartCommand weadog_projectile_sprite_source[];
void weadog_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void weadog_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void D_8015FCE8(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 weadog_tile_move_idle_direction_frames[];
extern u8 weadog_tile_move_hop_direction_frames[];
void D_80165CE8(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 weadog_timed_idle_direction_frames[];
extern u8 weadog_timed_hop_direction_frames[];
extern u8 weadog_timed_landing_direction_frames[];
void D_8016BCE8(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 weadog_slot_f_idle_direction_frames[];
extern u8 weadog_slot_f_hop_direction_frames[];
extern u8 weadog_slot_f_landing_direction_frames[];
void D_801718E0(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);

void finish_actor_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *entity);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum WeadogState {
    WEADOG_STATE_THROW_MEAT = 0x17, /* throw a piece of meat */
};

#endif
