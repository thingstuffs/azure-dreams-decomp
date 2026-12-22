#ifndef DUNGEON_PLAYER_ITEM_H
#define DUNGEON_PLAYER_ITEM_H

/* Function contracts owned by src/dungeon/player/item/ (decision 74; maintained by tools/headers). */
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
    s32 item_copy; /* packed item entry copied as a word */
    struct DungeonItemEntry *item;
    u8 pad_A0[2];
    s16 phase;
    s16 approach_ticks;
    u8 pad_A6[2];
    s16 lifetime;
    s16 visibility;
    s16 expiry_mode;
    s16 pulse;
    u8 pad_B0[4];
    s16 pulse_phase;
} HeldItemAttachment;

void update_held_item_attachment(HeldItemAttachment *effect, ObjectPosition *position,
                                 struct SpriteFrameState *visual);

void begin_deferred_item_action(ActorRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *unused_actor);
ObjectNodeHeader *begin_holding_item(void *actor, ObjectPosition *position, struct SpriteFrameState *sprite, struct DungeonItemEntry *item);
void copy_item_category_damage(u8 *entry, struct DungeonItemEntry *item);
void snapshot_inventory_familiar_records(void);
void begin_deferred_player_item_effect(void *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_2, ActorRecord *actor);


/* The final context is null for state 0x2D; a non-null context selects 0x2C. */
void begin_mode_selected_item_action(ActorRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *mode);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
s32 collect_ground_item(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *stats_actor);

s16 dispatch_selected_item_use(PlayerRecord *player, s16 item_id, s16 other_item_id);


void update_item_target_selection(PlayerRecord *state, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, ActorRecord *context);

void snapshot_inventory_and_familiars(void *input_state);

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

void restore_inventory_and_familiars(PlayerRecord *dungeon, ActorRecord *actor, u16 base_x, u16 base_y);

#endif
