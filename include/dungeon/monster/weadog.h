#ifndef DUNGEON_MONSTER_WEADOG_H
#define DUNGEON_MONSTER_WEADOG_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "shared/sprite_frame_state.h"

extern const SignedPair16 weadog_slot_g_direction_steps[8];

/* The 0x12 node installed by update_weadog_projectile_attack and advanced by the flight callback. */
typedef struct WeadogFlightBody {
    u8 pad_00[0x2C];
    s16 phase;
    s16 travel_started;
    u8 pad_30[4];
    s16 direction;
    s16 travel_frames;
    u8 pad_38[8];
    ActorRecord *owner;
    u8 pad_44[0x18];
    s8 tile_x;
    s8 tile_y;
    u8 pad_5E[0x0E];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 gravity;
} WeadogFlightBody;

/* WeadogFlightBody.phase controls the thrown meat in all three flight updates. */
enum WeadogFlightPhase {
    WEADOG_FLIGHT_FLY = 0, /* Move the meat along its arc and check the ground and obstacles */
    WEADOG_FLIGHT_LAND = 1, /* Move to the selected floor position and place the meat there */
    /* Shrink and drop without placing meat when there is no valid floor position */
    WEADOG_FLIGHT_SHRINK_AND_FALL = 2,
};

void update_weadog_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord *spawn_weadog(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void create_random_color_offset_effect(struct ObjectNodeHeader *parent, s16 initial_14, s32 unused, s16 timer,
                                       s16 offset_x, s16 offset_y, s16 offset_z);
void update_weadog_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

/* The flight callbacks use the velocity high halves as landing targets. */
void update_item_flight_to_floor(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite);

void update_weadog_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *unused_actor);

extern SpritePartCommand weadog_projectile_sprite_source[];
void weadog_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/monster/turn_dispatch.h"

void begin_weadog_throw(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite,
                        ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define WEADOG_STATE_THROW_MEAT 0x17 /* throw a piece of meat */

#endif
