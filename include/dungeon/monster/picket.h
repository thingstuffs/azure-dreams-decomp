#ifndef DUNGEON_MONSTER_PICKET_H
#define DUNGEON_MONSTER_PICKET_H
struct ActorRecord;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

void update_picket_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_picket_jump_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

/* create_picket_held_item_sprite copies the holder's tile and item. update_carried_item_drop_effect animates the
 * drop on screen and tries to place the item on or near that tile. */

void update_carried_item_drop_effect(ActorRecord *drop, ObjectPosition *position, SpriteFrameState *sprite);
void update_picket_steal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void create_picket_held_item_sprite(ObjectPosition *origin, SpriteFrameState *holder_sprite, ActorRecord *actor);

void update_picket_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void begin_picket_throw_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 dungeon_picket_exclamation_message[];
extern u8 dungeon_picket_steal_failed_tail_message[];
extern u8 dungeon_picket_steal_item_lead_message[];

/* The item that Picket took last. */
extern DungeonItemEntry picket_item_result;
DungeonItemEntry *take_item_from_tile_ahead_or_neighbor(SpriteFrameState *sprite, ActorRecord *actor);

void begin_picket_steal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                        ActorRecord *actor);

extern u8 picket_reset_direction_frames[];
extern u8 picket_steal_actor_suffix_text[];

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum PicketState {
    PICKET_STATE_STEAL = 0x17, /* Dash forward after the steal command. An enemy then tries to warp away. */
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
