#ifndef DUNGEON_MONSTER_GARUDA_H
#define DUNGEON_MONSTER_GARUDA_H

/* Prototypes of the functions defined in src/dungeon/monster/garuda/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void update_garuda_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);




void wait_garuda_mp_and_animate(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_creature_animation_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *creature);

void begin_garuda_abduct(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor);
struct ActorRecord *spawn_garuda_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_garuda_slot_f(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void complete_timed_tile_movement(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 garuda_frame_set[];


extern ActorActionHandler garuda_callbacks[];

struct ActorRecord *spawn_garuda_slot_c(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
struct ActorRecord *spawn_garuda_slot_d(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of update_garuda_actor. */

/* update_creature_animation_action at 0x8014D058. */
void update_creature_animation_and_action(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 garuda_walk_direction_frames[9];
extern u8 garuda_took_text[16];

/* ActorRecord.action_state_flags of this monster. */
#define GARUDA_TARGET_HOVERS 0x1000 /* the abducted actor was ACTOR_HOVERING; restored at the landing */
#define GARUDA_TARGET_NO_LANDING 0x2000 /* it had ACTION_NO_LANDING; cleared at the landing if not */
#define GARUDA_TARGET_NO_GRAVITY 0x4000 /* it had ACTION_NO_GRAVITY; cleared at the landing if not */

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum GarudaState {
    GARUDA_STATE_ABDUCT = 0x17, /* carry the actor ahead off to a random tile and land beside it */
};

/* ActorRecord.action_phase of the action with which Garuda takes an actor away. */
enum GarudaAbductPhase {
    GARUDA_ABDUCT_BEGIN = 0, /* save the callback and the flags of the target and start towards it; with both off screen go to CARRY_OFF */
    GARUDA_ABDUCT_APPROACH = 1, /* fly over the target */
    GARUDA_ABDUCT_CARRY_OFF = 2, /* rise with it, then place both on tiles of another room, if there is one; after 63 failures the target keeps its tile */
    GARUDA_ABDUCT_DESCEND = 3, /* come down there with it */
    GARUDA_ABDUCT_RELEASE = 4, /* move apart, give the target its callback back, spend MP; the phase then goes on to 5, which nothing reads */
};

#endif
