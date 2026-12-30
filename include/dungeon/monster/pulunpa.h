#ifndef DUNGEON_MONSTER_PULUNPA_H
#define DUNGEON_MONSTER_PULUNPA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Pulunpa also uses its sleep frames during MP recovery. */
extern u8 pulunpa_sleep_direction_frames[];

void update_pulunpa_quick_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);

void update_pulunpa_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);

void update_pulunpa_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pulunpa_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

void show_pulunpa_collar_takeover_message(ActorRecord *actor);
void show_collar_jack_attack_message(ActorRecord *body);

void choose_pulunpa_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pulunpa_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_carried_pulunpa(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pulunpa_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

struct ActorRecord *spawn_pulunpa(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

extern u8 pulunpa_move_direction_frames[];

extern s8 dungeon_pulunpa_collar_jack_attack_message[9];
extern u8 dungeon_pulunpa_collar_took_over_tail_message[9];
void update_pulunpa_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
#include "dungeon/monster/turn_dispatch.h"

s32 try_begin_pulunpa_familiar_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                           ActorRecord *actor);
s16 resolve_pulunpa_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 action_override);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define PULUNPA_STATE_REPLACE_FAMILIAR 0x17 /* send a familiar of the player away and take its side */

#endif
