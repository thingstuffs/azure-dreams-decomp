#ifndef DUNGEON_MONSTER_PICKET_H
#define DUNGEON_MONSTER_PICKET_H
struct ActorRecord;

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"



void update_picket_jump_to_tile(ActorRecord *jump_state, ObjectPosition *motion, SpriteFrameState *map_entity, ActorRecord *actor);
void update_picket_jump_attack(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);



/* Body of the held-item drop node: create_picket_held_item_sprite fills the target tile and the item word and installs
 * update_picket_item_drop_effect, which moves the node to the tile and places the item there. */
typedef struct PicketItemDropBody {
    u8 pad_00[0x48];
    DungeonItemEntry drop_item_descriptor; /* the carrier's item record, copied whole and passed by address to the floor placement */
    u8 pad_4C[0x4A];
    u16 timer; /* settle ticks of phase 1 */
    u8 pad_98[0x3];
    u8 phase;
    u8 pad_9C[0xC];
    s16 tile_x; /* target tile */
    s16 tile_y;
} PicketItemDropBody;

void update_picket_item_drop_effect(PicketItemDropBody *drop, ObjectPosition *motion, SpriteFrameState *visual);
void update_picket_dash_and_retreat(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

void create_picket_held_item_sprite(ObjectPosition *source, SpriteFrameState *holder_sprite, ActorRecord *appearance);

DungeonItemEntry *move_eligible_item(SpriteFrameState *origin, ActorRecord *actor);
DungeonItemEntry *pick_up_adjacent_item(SpriteFrameState *origin, ActorRecord *actor);
/* Each placement returns the item slot that start_picket_steal_attempt copies. */
DungeonItemEntry *func_80170908(SpriteFrameState *origin, ActorRecord *actor);
void update_picket_behavior(ActorRecord *actor, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);

void start_picket_action_if_idle(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

extern u8 dungeon_picket_exclamation_message[];
extern u8 dungeon_picket_steal_failed_tail_message[];
extern u8 dungeon_picket_steal_item_lead_message[];

/* Item results filled by pick_up_adjacent_item and move_eligible_item. */
extern DungeonItemEntry D_8015CFE4[];
extern DungeonItemEntry D_80162FE4[];

/* Picket places update_dragon_motion_and_facing at this entry. */
void D_80170CC8(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part);

s32 *take_item_from_tile_ahead_or_neighbor(SpriteFrameState *origin, ActorRecord *actor);

void start_picket_steal_attempt(ActorRecord *owner, ObjectPosition *unused, SpriteFrameState *part, ActorRecord *actor);

extern u8 picket_frame_set_3[];
extern u8 picket_steal_actor_suffix_text[];

/* This placed item drop callback is installed by the Viper appearance effect. */
void func_80173770(PicketItemDropBody *drop, ObjectPosition *motion, SpriteFrameState *visual);

#endif
