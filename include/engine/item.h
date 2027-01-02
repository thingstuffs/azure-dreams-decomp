#ifndef ENGINE_ITEM_H
#define ENGINE_ITEM_H
/* Item records, values, display, data slots and sorting. */

#include "common.h"
#include "shared/game_state.h"
#include "shared/sprite_part_command.h"

struct DungeonItemEntry;
struct ObjectNodeHeader;

struct ActorRecord;
const char *get_item_label_and_text_style(struct DungeonItemEntry *item, s32 *out_mode);

/* Twenty-byte item record. Category 19 stores the species name and description. Other categories choose text by
 * state and may use a runtime data slot for the unknown name. compute_item_value selects and scales the buy or sell
 * price before any callback adjusts it. */
typedef struct ItemRecord {
    u16 flags; /* enum ItemRecordFlags; the monsters of category 19 use the bits for their menu commands */
    s16 icon_index;
    const char *name;
    const char *description;
    char *unidentified_name;
    u16 base_buy_price;
    u16 base_sell_price;
} ItemRecord;

/* ItemRecord.flags. */
enum ItemRecordFlags {
    ITEM_NEVER_RANDOM = 0x10,       /* neither the floor items nor a Barong's exchange pick it */
    ITEM_ONLY_IN_SECOND_TOWER = 0x40, /* on the floor only in DUNGEON_MODE_SECOND_TOWER */
    ITEM_NAME_ALWAYS_KNOWN = 0x200, /* mark_category_items leaves it alone */
    ITEM_NAME_UNKNOWN = 0x400,      /* the player has not found out what it is: the lists show the made-up name of its slot. Kept in GameState.item_mark_bits */
    ITEM_ASKS_SECOND_ITEM = 0x800,  /* using it asks for another item, see ITEM_MARKED */
    /* Keep the two low bits after dividing the masked flags to get the item's rarity index */
    ITEM_RARITY_INDEX_MASK = 3,
    ITEM_RARITY_UNIT = 0x1000, /* Each 0x1000 in the masked field adds one rarity level */
    ITEM_RARITY_MASK = 0x3000,      /* 0 often to 3 almost never: weights 0x80, 0x55, 0x20 and 1 of the floor items */
    ITEM_METAL = 0x8000             /* it rusts, conducts an electric shock, and is fed to a monster as a piece of equipment */
};

/* Nonzero record formats use 12-byte entries. The icon index at +2 selects drawing commands. The name and
 * description pointers are at +4 and +8. */
typedef struct ShortItemRecord {
    u16 flags;
    s16 icon_index;
    const char *name;
    const char *description;
} ShortItemRecord;

/* Only occupied data slots participate in the category shuffle. */
typedef struct ItemDataShuffle {
    u8 indices[0x40];
    char *slots[0x40];
} ItemDataShuffle;

/* ItemCategory.name_format: what stands beside the name and which commands the item menu offers */
enum ItemNameFormat {
    ITEM_FORMAT_PLAIN = 0, /* also balls, with their charges, and coins */
    ITEM_FORMAT_EQUIPMENT = 1, /* the bonus with its sign, marks for cursed and in use */
    ITEM_FORMAT_EGG = 2,
    ITEM_FORMAT_FAMILIAR = 3,
    ITEM_FORMAT_TRAP = 4,
    ITEM_FORMAT_ELEVATOR = 5 /* only the table of categories holds it, no routine tests it */
};

/* Record format (+0) selects 20- versus 12-byte entries. Name format (+0x10)
 * independently selects the modifier/status text emitted by format_item_amount_and_marks.
 * Unknown trailing bytes remain live/unknown, rather than claimed padding. */
typedef struct ItemCategory {
    u8 record_format;
    u8 flags;
    u8 count;
    u8 multiplier_index;
    const char *label;
    s32 (*adjust_price)(s32, void *, void *, void *);
    /* UNION: record_format selects the arm: zero means `full` (20-byte ItemRecord entries), nonzero means `brief`
     * (12-byte ShortItemRecord entries). get_item_label_and_text_style, get_item_icon and
     * create_randomized_item_object test it and read this same pointer either way. */
    union {
        ItemRecord *full;
        ShortItemRecord *brief;
    } records;
    u8 name_format; /* enum ItemNameFormat */
    u8 unk_11[3];
} ItemCategory;

extern ItemCategory itemCategoryTable[];
/* item_category_groups: the dungeon name for the same resident table (0x80073414); readers index it by category
 * and use .records/.count/.name_format. Only categories using the long record format index as ItemRecord arrays. */
extern ItemCategory item_category_groups[];
/* Element zero holds the category-19 records. The size [4] is on purpose, without it the access does not
 * match; it is not a species count. */
extern ItemRecord *monster_species_table[4];

/* ItemDataSlotRecord (resident item-data slot, 19-byte stride) is declared in shared/game_state.h. */

/* calc_item_value.c */
s32 compute_item_value(struct DungeonItemEntry *item, s32 use_sell_price);
s32 get_coin_value(struct DungeonItemEntry *item);

/* create_item_label.c */
struct SpritePartTexture *create_item_label(struct DungeonItemEntry *item);
void submit_item_description_or_fallback(struct DungeonItemEntry *item, char *const *fallbacks);
int is_lifted_familiar_item(struct DungeonItemEntry *item);

/* create_item_view_for_entry.c */
struct ObjectNodeHeader *create_item_view_for_entry(struct ObjectNodeHeader *owner, char *item_text, int subtype);

/* decode_glyph_rectangle.c */
SpritePartTextureRect *decode_glyph_rectangle(SpritePartTextureRect *dest, u8 glyph_code);

/* delete_items_and_reset_state.c */
void remove_items_and_reset_state(void);

/* delete_negative_town_slot_familiar_items.c */
void remove_negative_town_slot_familiar_items(void);

/* find_item_data_slot.c */
int find_item_data_slot(int kind, int subtype);

/* free_item_data_slot.c */
void free_item_data_slot(int kind, int subtype);

/* shuffle_byte_array.c */
void shuffle_byte_array(u8 *bytes, s32 length);

/* get_dungeon_item_identification_flags.c */
s32 get_dungeon_item_identification_flags(struct DungeonItemEntry *item);

/* get_item_data_record.c */
ItemDataSlotRecord *get_item_data_record(int category, int item);

/* get_or_create_item_data.c */
ItemDataSlotRecord *get_or_create_item_data(s32 category, s32 index);

/* update_node_removal_counter.c */
struct NodeRemovalCounter;
void update_node_removal_counter(void *body, struct NodeRemovalCounter *counter);

/* open_view_alternate.c */
struct ObjectNodeHeader *open_familiar_assignment_item_view(struct ObjectNodeHeader *owner, s32 list_index,
                                                            struct DungeonItemEntry *item);

/* open_view_default.c */
struct ObjectNodeHeader *open_familiar_item_view(struct ObjectNodeHeader *owner, s32 list_index,
                                                 struct DungeonItemEntry *item);

/* open_non_familiar_item_view.c */
struct ObjectNodeHeader *open_non_familiar_item_view(struct ObjectNodeHeader *owner, s32 list_index,
                                                     struct DungeonItemEntry *item);

/* open_view_secondary.c */
struct ObjectNodeHeader *open_action_menu_item_view(struct ObjectNodeHeader *owner, s32 list_index,
                                                    struct DungeonItemEntry *item);

/* release_counted_entries.c */
void release_counted_entries(void **entries, s32 count);

/* release_null_terminated_entries.c */
/* The lists hold blocks from alloc_node_body of any kind: a part table, banks of parts and banks of positions. */
void release_null_terminated_entries(void **entries);

/* resolve_familiar_slot_value.c */
struct ActorRecord *resolve_familiar_slot_actor(int index);

/* category_sort.c */
void selection_sort_elements(u8 *base, s32 count, s32 size, s32 (*compar)(void *, void *));

/* shuffle_category_item_data.c */
void shuffle_category_item_data(s32 category);

/* shuffle_item_data_within_categories.c */
void shuffle_item_data_within_categories(void);

#include "shared/dungeon_item_entries.h"
struct ActorRecord *get_familiar_item_actor(DungeonItemEntry *item);

struct SpritePartTexture;
union CommandSlot *format_item_amount_and_marks(struct SpritePartTexture *glyphs, DungeonItemEntry *item);

extern char item_description_buffer[0x40];

struct ItemDataSlotRecord;
struct ItemDataSlotRecord *alloc_item_data_slot(s32 kind, s32 subtype);

#endif
