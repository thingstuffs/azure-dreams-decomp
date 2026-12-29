#ifndef SHARED_DUNGEON_ITEM_ENTRIES_H
#define SHARED_DUNGEON_ITEM_ENTRIES_H
/* Four-byte item records. The second byte is zero in a free slot and is
 * compared with item kinds (including 0x13). The loader writes all four bytes;
 * whole-word copies retain explicit word views. Sixty-four entries are cleared
 * with 0x100 bytes and scanned with a bound of 64. */
/* Four-byte item descriptor in the floor item pool.
 * reset_dungeon_runtime_state clears 64 entries; the floor spawn routine fills free entries. */
typedef struct DungeonItemEntry {
    /* 0x00 */ unsigned char subtype; /* item subtype within the category stored in kind */
    /* 0x01 */ unsigned char kind; /* item category; zero marks a free entry in the 64-slot floor pool */
    /* 0x02 */ signed char amount; /* signed per-item value (enhancement or charges); the item-name formatter prints it signed */
    /* 0x03 */ unsigned char flags;
} DungeonItemEntry;
/* Clears an entry. It is four bytes, byte aligned; the game clears it with one word store. */
#define CLEAR_ITEM_ENTRY(entry) (*(int *)(entry) = 0)
/* DungeonItemEntry.flags. The byte is used in four ways: by items, by the traps of a floor, by the lists of a shop, and
 * by familiars, whose low bits are the index of their record. For coins the low five bits times ten multiply the amount. */
/* The weapon or shield worn, the familiar that is out, the item whose effect is running, and the sword a Troll carries.
 * An item of a monster with this flag is neither dropped nor stolen. */
#define ITEM_IN_USE 0x20
#define ITEM_CURSED 0x40 /* a sword, wand or shield that cannot be taken off */
#define ITEM_MARKED 0x40 /* the same bit in the item menu: chosen first, while the menu asks for the second item */
#define ITEM_UNIDENTIFIED 0x80 /* the name is shown without its amount until the item is identified or worn */

/* The flags of a trap in floor_objects. */
#define TRAP_STAYS_HIDDEN 0x40 /* stepping on it does not reveal it, and neither the map nor a message shows it */
#define TRAP_HIDDEN 0x80 /* not seen yet; only a hidden trap goes off */

/* The flags of a familiar. */
#define FAMILIAR_RECORD_MASK 0x1F /* carried by the player: index of its record, 0 to 19, or 20 for the familiar the
                                   * player lifts */
#define TOWN_MONSTER_RECORD_MASK 0x3F /* kept in town: index into GameState.town_monsters */

/* The flags in a list of goods. */
#define SHOP_ENTRY_SELECTED 0x20
#define SHOP_ENTRY_UNAVAILABLE 0x80 /* shown in grey, cannot be selected: goods already owned, or without a price */

#define GROUND_ITEM_COUNT 64
#define FLOOR_OBJECT_COUNT 32
extern DungeonItemEntry dungeon_ground_items[GROUND_ITEM_COUNT];
/* Objects the floor generator places: traps (kind 0x15, flags bit 0x80 hidden, 0x40 kept)
 * and monsters waiting to spawn (kind 0x13, amount = their level); entry i pairs with
 * position entry i of dungeon_floor_object_positions. clear_dungeon_object_entries clears 32. */
extern DungeonItemEntry floor_objects[FLOOR_OBJECT_COUNT];
/* Copy of the selected floor item, or a two-byte lookup result with kind 0x14. */
extern DungeonItemEntry temporary_item_record;

/* Position metadata paired with a floor item. The floor generators walk
 * twelve-byte entries. Setup clears 64 entries with 0x300 bytes. The lift and
 * drop paths read both heights. The renderer consumes the sprite source at +8. */
struct SpritePartCommand;
typedef struct DungeonItemPosition {
    unsigned char x;
    unsigned char y;
    short height;
    short ground_height;
    unsigned char pad_06;
    unsigned char field_07;
    struct SpritePartCommand *sprite_source; /* the item's sprite source: get_item_sprite_source, or the thrown item's own source */
} DungeonItemPosition;
extern DungeonItemPosition dungeon_ground_item_positions[GROUND_ITEM_COUNT];

/* Ground items and their positions use the same final array index. */
enum GroundItemIndex {
    GROUND_ITEM_LAST_INDEX = 0x3F, /* Start a reverse pass at the last of the 64 ground item slots */
};

/* The low bits of a coin's DungeonItemEntry.flags scale its amount. */
enum CoinValueScale {
    COIN_VALUE_UNITS = 0, /* The stored amount is paid as it is */
    COIN_VALUE_TENS = 1, /* Gold coins pay ten times their stored amount */
};

/* DungeonItemEntry packs kind above subtype in the item key halfword. */
enum ItemKeyField {
    ITEM_KIND_SHIFT = 8, /* Place the item kind above the subtype when building a packed item key */
};

/* DungeonItemEntry occupies one word in both item pools. */
enum DungeonItemSize {
    DUNGEON_ITEM_BYTES = 4, /* Divide the distance from the pool base by the record size to obtain an item index */
};

#endif
