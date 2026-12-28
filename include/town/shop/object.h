#ifndef TOWN_SHOP_OBJECT_H
#define TOWN_SHOP_OBJECT_H
/* Prototypes of the functions defined in src/town/shop/object/. */

#include "common.h"
#include "shared/item_menu.h"
#include "shared/menu_display.h"
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"

struct ActorRecord;
#include "shared/dungeon_item_entries.h"
struct ItemMenuTransition;
struct AlternateStorageOwner;
struct StorageMenuObject;
struct S_800B1730_0;

/* Two words passed to the CD read command. */
typedef struct MonsterStatusCdDescriptor {
    s32 sectors_and_destination;
    s32 sector;
} MonsterStatusCdDescriptor;

/* Allocated shop status body advanced through its first callback. */
typedef struct ShopFirstCallbackObject {
    /* 0x00 */ void (*first_callback)(struct ShopFirstCallbackObject *object);
    /* 0x04 */ struct ActorRecord *actor;
    /* 0x08 */ s16 slot_index; /* selects the display-entry setup path */
    /* 0x0A */ s16 species_code;
    /* 0x0C */ s16 unk_0C;
    /* 0x0E */ s16 opening_step; /* monster-status opening sequence */
    /* 0x10 */ s32 palette_index;
    /* 0x14 */ SpritePartCommand *texture; /* third argument forwarded by the display-entry setup */
    /* 0x18 */ u8 pad_18[0x48];
    /* 0x60 */ StorageDisplayBlock display_template;
    /* 0x70 */ ItemMenuDisplayPosition display_position;
    /* 0x7C */ ItemMenuDisplayPosition resource_position;
    /* 0x88 */ ItemMenuPart display;
    /* 0x98 */ ItemMenuPart **parts;
    /* 0x9C */ void *allocations[6]; /* part table, two banks of two buffers and the null terminator */
    /* 0xB4 */ u8 pad_B4[0x1C];
    /* 0xD0 */ struct CdQueueEntry *read_handle;
    /* 0xD4 */ struct CdQueueEntry *completion_handle;
    /* 0xD8 */ MonsterStatusCdDescriptor read_descriptor;
    /* 0xE0 */ u32 *image_buffer; /* the picture as read from the disc; its palettes follow at word 0x80, eight words each */
} ShopFirstCallbackObject;

/* create_monster_status_object.c */
void *create_monster_status_object(struct ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z);

/* create_item_menu_handler_object.c */
ItemMenuObjectNode *create_item_menu_handler_object(ItemMenuStateNode *owner);

/* initialize_storage_menu_slots.c */
void initialize_storage_menu_slots(struct AlternateStorageOwner *menu);

/* initialize_item_menu_object_slots.c */
void initialize_item_menu_object_slots(ItemMenuObject *object);

/* initialize_storage_menu_resources.c */
s32 initialize_storage_menu_resources(struct StorageMenuObject *menu, s32 resource_id);

/* ease_paired_objects_to_presets.c */
struct ItemMenuInputObject;
void ease_paired_objects_to_presets(struct ItemMenuInputObject *pair_state);

/* invoke_item_menu_node_callback.c */
void invoke_item_menu_node_callback(struct ItemMenuTransition *transition);

/* invoke_object_first_callback.c */
void invoke_object_first_callback(ShopFirstCallbackObject *obj);

/* link_item_menu_object_entries.c */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts);

/* lshop_g00008.c */
void clear_carried_familiar_and_town_monster(DungeonItemEntry *object_ref);
void release_lshop_entry(s32 slotIndex);
void compact_lshop_entry_list(void);
DungeonItemEntry *find_unused_item_slot(DungeonItemEntry **slot_list);
void append_town_item(const DungeonItemEntry *item);

/* apply_shop_object_slot_colors.c */
void apply_shop_object_slot_colors(ObjectNodeHeader *node);

/* set_advance_inner_value_callback.c */
void set_advance_inner_value_callback(ObjectNodeHeader *object);

/* set_apply_record_values_callback.c */
void start_closing_item_move_menu(ObjectNodeHeader *object);

/* set_shop_fade_out_callback.c */
void set_shop_fade_out_callback(ObjectNodeHeader *object);

/* set_shop_object_ready.c */
void set_shop_object_ready(ObjectNodeHeader *node);



void func_800B2F88(void *ptr);

void func_800B331C(void *ptr);

/* The value a released shop object slot holds. */
#define SHOP_ITEM_SLOT_EMPTY ((DungeonItemEntry *)-1)

#endif
