#ifndef DUNGEON_MONSTER_GARUDA_H
#define DUNGEON_MONSTER_GARUDA_H

/* Prototypes of the functions defined in src/dungeon/monster/garuda/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void update_garuda_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);




void wait_garuda_mp_and_animate(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_creature_animation_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *creature);

void begin_garuda_walk(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor);
void *spawn_garuda_slot_a(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
void *spawn_garuda_slot_f(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

void complete_timed_tile_movement(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);

extern u8 garuda_frame_set[];


extern ActorActionHandler garuda_callbacks[];

void *spawn_garuda_slot_c(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void *spawn_garuda_slot_d(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of update_garuda_actor. */
void func_8014CA78(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* update_creature_animation_action at 0x8014D058. */
void update_creature_animation_and_action(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

extern u8 garuda_walk_direction_frames[9];
extern u8 garuda_walk_infix_text[16];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum GarudaState {
    GARUDA_STATE_PAIRED_MOVE = 0x17, /* move together with the partner actor */
};

#endif
