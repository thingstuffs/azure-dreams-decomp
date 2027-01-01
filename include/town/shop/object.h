#ifndef TOWN_SHOP_OBJECT_H
#define TOWN_SHOP_OBJECT_H
/* Prototypes of the functions defined in src/town/shop/object/. */

#include "engine/scene/command_words.h"
#include "common.h"
#include "shared/item_menu.h"
#include "shared/menu_display.h"
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "slus/display_commands.h"

struct ActorRecord;
#include "shared/dungeon_item_entries.h"
struct ItemMenuTransition;
struct AlternateStorageOwner;
struct StorageMenuObject;
struct S_800B1730_0;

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
    /* 0x18 */ PanelRectangleCommands panel;
    /* 0x60 */ MenuDisplayBlock display_template;
    /* 0x70 */ ItemMenuDisplayPosition display_position;
    /* 0x7C */ ItemMenuDisplayPosition resource_position;
    /* 0x88 */ ItemMenuPart display;
    /* 0x98 */ ItemMenuPart **parts;
    /* 0x9C */ void *allocations[6]; /* part table, two banks of two buffers and the null terminator */
    /* 0xB4 */ u8 pad_B4[0x1C];
    /* 0xD0 */ struct CdQueueEntry *read_handle;
    /* 0xD4 */ struct CdQueueEntry *completion_handle;
    /* 0xD8 */ CdReadCommand read_descriptor;
    /* 0xE0 */ u32 *image_buffer; /* the picture as read from the disc; its palettes follow at word 0x80, eight words each */
} ShopFirstCallbackObject;

/* ShopFirstCallbackObject.slot_index selects the layout and sprite cache slot. */
enum CachedStatusSlot {
    CACHED_STATUS_PLAYER_SLOT = 0, /* Use the player layout with equipment bonuses */
    /* Second place of the status display: the first companion, or a monster of the town */
    CACHED_STATUS_FIRST_ALLY_SLOT = 1,
    CACHED_STATUS_SECOND_ALLY_SLOT = 2, /* Keep the second companion in its own sprite cache slot */
    CACHED_STATUS_PREVIEW_SLOT = 3, /* Reserve a separate status display for a familiar prompt or fusion preview */
};

/* Values of ShopFirstCallbackObject.opening_step. */
enum StatusOpeningStep {
    STATUS_FIRST_SPACING_STEP = 0, /* Use the first opening frame to position both icons and set the panel height */
    /* Use the preceding icon ID for the first icon and set the final spacing and height */
    STATUS_LAST_SPACING_STEP = 4,
    /* After five spacing updates the callback builds the status display and goes idle */
    STATUS_SPACING_STEP_COUNT = 5,
};

/* create_monster_status_object.c */
struct ObjectNodeHeader *create_monster_status_object(struct ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z);

/* create_item_menu_handler_object.c */
ItemMenuObjectNode *create_item_menu_handler_object(ObjectNodeHeader *owner);

/* initialize_storage_menu_slots.c */
void init_storage_menu_slots(struct AlternateStorageOwner *menu);

/* initialize_item_menu_object_slots.c */
void init_item_menu_object_slots(ItemMenuObject *object);

/* initialize_storage_menu_resources.c */
s32 alloc_storage_menu_resources(struct StorageMenuObject *menu, s32 entry_count);

/* ease_paired_objects_to_presets.c */
struct ItemMenuInputObject;
void ease_paired_objects_to_presets(struct ItemMenuInputObject *pair_state);

/* invoke_item_menu_node_callback.c */
void invoke_item_menu_node_callback(struct ItemMenuTransition *transition);

/* invoke_object_first_callback.c */
void invoke_object_first_callback(ShopFirstCallbackObject *obj);

/* link_item_menu_object_entries.c */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts);

/* carried_item_list.c */
void clear_carried_familiar_and_town_monster(DungeonItemEntry *object_ref);
void release_lshop_entry(s32 slotIndex);
void compact_lshop_entry_list(void);
DungeonItemEntry *find_unused_item_slot(DungeonItemEntry **slot_list);
void append_town_item(const DungeonItemEntry *item);

/* apply_shop_object_slot_colors.c */
void apply_shop_object_slot_colors(ObjectNodeHeader *node);

/* set_advance_inner_value_callback.c */
void set_advance_inner_value_callback(ObjectNodeHeader *object);

/* start_closing_item_move_menu.c */
void start_closing_item_move_menu(ObjectNodeHeader *object);

/* set_shop_fade_out_callback.c */
void set_shop_fade_out_callback(ObjectNodeHeader *object);

/* set_shop_object_ready.c */
void set_shop_object_ready(ObjectNodeHeader *node);

void arrange_ten_objects_in_menu_columns_b(void *ptr);

void position_item_menu_side_indicators_b(void *ptr);

/* The value a released shop object slot holds. */
#define SHOP_ITEM_SLOT_EMPTY ((DungeonItemEntry *)-1)

/* The player layout uses these slots of ShopFirstCallbackObject.parts for stats and equipment. */
enum PlayerPanelPart {
    PLAYER_PANEL_BONUSES = 2, /* The dungeon displays the weapon and shield bonuses */
    PLAYER_PANEL_NAME = 3, /* Show the player's name, title and status */
    PLAYER_PANEL_VITALS = 4, /* Show the player's level and HP */
    PLAYER_PANEL_GAUGE = 5, /* Draw the player's full and half gauge markers */
    PLAYER_PANEL_ITEM_NAMES = 6, /* The equipped item names start here */
    PLAYER_PANEL_ITEM_VALUES = 9, /* Signed equipment amounts start here */
    PLAYER_PANEL_ITEM_ICONS = 12, /* The equipment icons start here */
};

/* These slots of ShopFirstCallbackObject.parts are shared by player and monster displays. */
enum StatusPart {
    STATUS_PART_SHARED_SPRITE = 0, /* Draw the shared status sprite at the portrait position */
    STATUS_PART_PICTURE = 1, /* Draw the picture supplied for the displayed actor */
    STATUS_PART_STAT_VALUES = 18, /* Show current and base attack and defense with change indicators */
    STATUS_PART_STAT_LABELS = 19, /* Label the attack and defense columns */
};

/* The monster layout uses these slots of ShopFirstCallbackObject.parts for the selected familiar. */
enum MonsterPanelPart {
    MONSTER_PANEL_ELEMENT = 2, /* Show the icon for the actor's highest priority element */
    MONSTER_PANEL_NAME = 4, /* Show the monster's name and status on one line */
    MONSTER_PANEL_VITALS = 5, /* Show level, current and maximum HP, and current and maximum MP */
    MONSTER_PANEL_SPECIES = 6, /* Show the species name in the style chosen for its town slot */
    MONSTER_PANEL_GAUGE = 7, /* Show the monster's gauge using full and half markers */
    MONSTER_PANEL_DETAIL_NAME_BASE = 8, /* Start the rows of ability or item names */
    MONSTER_PANEL_DETAIL_VALUE_BASE = 11, /* Start the rows of ability levels or item amounts */
    MONSTER_PANEL_DETAIL_ICON_BASE = 14, /* Start the ability and item icons and hide unused rows */
    MONSTER_PANEL_ASSIGNMENT_MARKER = 20, /* The dungeon panel marks the familiar's assigned slot when it has one */
};

/* The town status chain uses the tail of ShopFirstCallbackObject.parts for its opening animation. */
enum TownStatusPart {
    TOWN_STATUS_OPENING_BASE = 20, /* The two town opening icons start here */
    TOWN_STATUS_PANEL = 23, /* The town panel height follows the opening icons */
    TOWN_STATUS_PART_COUNT = 24, /* Allocate and release this many town parts and use the count as the chain limit */
};

#endif
