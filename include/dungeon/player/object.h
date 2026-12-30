#ifndef DUNGEON_PLAYER_OBJECT_H
#define DUNGEON_PLAYER_OBJECT_H

/* Prototypes of the functions defined in src/dungeon/player/object/. */
#include "dungeon/player/object/experience.h"
#include "common.h"
#include "dungeon/player/object/action_state.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
void begin_throw_carried_object(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                ActorRecord *actor);
void clear_counted_action(void);
s32 find_free_familiar_record_slot(void);
struct DungeonItemEntry *register_item_object_in_free_slot(struct DungeonItemEntry *item_record, const u8 *lead_text,
                                                           const u8 *tail_text, s16 show_message);
void begin_put_down_if_space(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_throw_carried_object(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *animation,
                                 ActorRecord *entity);

/* dungeon/player/object/can_entity_gain_level.c */
s16 check_entity_interaction_compatibility(ActorRecord *entity, ActorRecord *other_entity);
#include "dungeon/player/object/set_record_integer_tile_center_api.h"

void mark_linked_manoevas_to_leave(struct ActorRecord *owner_entity);

struct DungeonItemEntry *detach_record_and_update_slot_state(ActorRecord *actor);

void update_lift_object(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *animation,
                        PlayerRecord *owner);
s32 try_begin_lift_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor);

extern u8 dungeon_item_registered_into_bag_tail_message[];
extern u8 dungeon_lift_floor_forbidden_tail_message[];
extern u8 dungeon_lift_object_dislike_tail_message[];
extern u8 dungeon_lift_object_too_heavy_tail_message[];

/* The flag argument to register_item_object_in_free_slot controls the success message. */
enum BagSuccessMessage {
    BAG_SUPPRESS_SUCCESS_MESSAGE = 0, /* Skip the success text but still report a full bag */
    BAG_SHOW_SUCCESS_MESSAGE = 1, /* Show the item name and the message that it went into the bag */
};

#endif
