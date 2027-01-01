#ifndef DUNGEON_PLAYER_ITEM_H
#define DUNGEON_PLAYER_ITEM_H

/* Prototypes of the functions defined in src/dungeon/player/item/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"

struct DungeonItemEntry;
struct SpriteFrameState;
struct SpriteFrameState;

/* Item-render node payload installed by the pickup, holding and item-use actions. */
typedef struct HeldItemAttachment {
    /* PAD: The 154 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x8C];
    ObjectPosition *target_position;
    struct SpriteFrameState *source_sprite;
    u8 pad_94[4];
    /* Pickup points item here. Holding keeps a local copy and points item at the shared held item. */
    DungeonItemEntry item_copy;
    struct DungeonItemEntry *item;
    u8 pad_A0[2];
    s16 phase;
    s16 approach_ticks;
    u8 pad_A6[2];
    s16 lifetime;
    s16 attachment_mode;
    s16 expiry_mode;
    s16 pulse;
    u8 pad_B0[4];
    s16 pulse_phase;
} HeldItemAttachment;

enum HeldItemPhase {
    HELD_BEGIN_APPROACH = 0,
    HELD_TRACK_ATTACHMENT = 1
};

enum HeldItemAttachmentMode {
    HELD_HIDE_UNTIL_ATTACHED = 0,
    HELD_REMOVE_IF_MISSING_UNLESS_PULSING = 1,
    HELD_IGNORE_MISSING_ATTACHMENT = 2
};

/* HeldItemAttachment.expiry_mode controls what happens when lifetime runs out. */
enum HeldItemExpiry {
    HELD_EXPIRE_WHEN_DETACHED = 0, /* Remove the attachment when its position is no longer updated */
    HELD_EXPIRE_CARRY = 1, /* Create a carried item and remove the attachment on success */
    HELD_EXPIRE_REMOVE = 2, /* Remove the attachment immediately without creating a carried item */
};

void update_held_item_attachment(HeldItemAttachment *effect, ObjectPosition *position,
                                 struct SpriteFrameState *sprite);

void begin_player_eating(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite,
                         ActorRecord *unused_actor);
ObjectNodeHeader *begin_holding_item(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite,
                                     struct DungeonItemEntry *item);
void set_thrown_item_attack_and_luck(struct ActorRecord *actor, struct DungeonItemEntry *item);
void snapshot_inventory_familiar_records(void);
void begin_deferred_player_item_effect(ActorRecord *body, ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite, ActorRecord *actor);

/* Sets the action to PLAYER_STATE_USE_ITEM, or to the next one (0x2D) when actor_or_null is null. */
void begin_mode_selected_item_action(ActorRecord *body, ObjectPosition *unused_position,
                                     struct SpriteFrameState *unused_sprite, ActorRecord *actor);

s16 collect_ground_item(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite,
                        struct ActorRecord *stats_actor);

s16 dispatch_selected_item_use(PlayerRecord *player, s16 item_selector, s16 secondary_selector);

void update_item_target_selection(PlayerRecord *player, ObjectPosition *unused_position,
                                  struct SpriteFrameState *unused_sprite, ActorRecord *actor);

void snapshot_inventory_and_familiars(PlayerRecord *player);

extern char dungeon_ground_item_bag_full_message[];
extern char dungeon_ground_item_collect_obtained_tail_message[];
extern char dungeon_ground_item_obtained_first_tail_message[];
extern char dungeon_ground_item_obtained_second_tail_message[];
extern char dungeon_ground_item_two_familiars_first_line_message[];
extern char dungeon_ground_item_two_familiars_second_line_message[];
extern char dungeon_ground_item_you_are_on_first_lead_message[];
extern char dungeon_ground_item_you_are_on_second_lead_message[];
extern char dungeon_ground_item_you_are_on_third_lead_message[];
extern u8 dungeon_item_held_cursed_cannot_remove_tail_message[];
extern u8 dungeon_item_held_tail_message[];
extern u8 dungeon_item_held_taken_off_tail_message[];
extern u8 dungeon_item_hold_conflict_lead_message[];
extern u8 item_kind_damage_values[];

extern char dungeon_ground_item_underfoot_message_suffix[];

void restore_inventory_and_familiars(PlayerRecord *player, ActorRecord *actor, u16 base_x, u16 base_y);

#endif
