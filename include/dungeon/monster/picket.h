#ifndef DUNGEON_MONSTER_PICKET_H
#define DUNGEON_MONSTER_PICKET_H
struct ActorRecord;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void update_picket_jump_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_picket_jump_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



/* The held-item drop node: create_picket_held_item_sprite fills the target tile and the carried item and installs
 * update_carried_item_drop_effect, which moves the node to the tile and places the item there. */

void update_carried_item_drop_effect(ActorRecord *drop, ObjectPosition *motion, SpriteFrameState *visual);
void update_picket_steal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void create_picket_held_item_sprite(ObjectPosition *origin, SpriteFrameState *holder_sprite, ActorRecord *actor);

DungeonItemEntry *move_eligible_item(SpriteFrameState *sprite, ActorRecord *actor);
DungeonItemEntry *pick_up_adjacent_item(SpriteFrameState *sprite, ActorRecord *actor);
/* Each placement returns the item slot that begin_picket_steal copies. */
DungeonItemEntry *func_80170908(SpriteFrameState *origin, ActorRecord *actor);
void update_picket_behavior(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

void begin_picket_throw_up(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 dungeon_picket_exclamation_message[];
extern u8 dungeon_picket_steal_failed_tail_message[];
extern u8 dungeon_picket_steal_item_lead_message[];

/* Item results filled by pick_up_adjacent_item and move_eligible_item. */

/* Picket places update_monster_motion_and_facing at this entry. */

s32 *take_item_from_tile_ahead_or_neighbor(SpriteFrameState *sprite, ActorRecord *actor);

void begin_picket_steal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part, ActorRecord *actor);

extern u8 picket_frame_set_3[];
extern u8 picket_steal_actor_suffix_text[];

/* This placed item drop callback is installed by the Viper appearance effect. */
void func_80173770(ActorRecord *drop, ObjectPosition *motion, SpriteFrameState *visual);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum PicketState {
    PICKET_STATE_STEAL = 0x17, /* dash at the actor ahead after the theft was tried; an enemy moves away */
    PICKET_STATE_THROW_UP = 0x18, /* throw the carried item on the floor and carry nothing */
};

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum PicketSleepPhase {
    PICKET_SLEEP_BEGIN = 0, /* wait for the end of the running frames */
    PICKET_SLEEP_WAIT = 1, /* wait asleep */
    PICKET_SLEEP_WAKE = 2, /* wait for the end of the first frames after the sleep */
    PICKET_SLEEP_END = 3, /* wait for the end of the next ones, then give control back */
};

#endif
