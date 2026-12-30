#ifndef SHARED_ITEM_IDS_H
#define SHARED_ITEM_IDS_H

/* Four-byte item descriptors: ID at +0, category at +1. Category names come
 * from itemCategoryTable and its game text; unrelated layout/format fields
 * and item-action callback modes are not this enum. */
enum ItemKind {
    ITEM_KIND_NONE = 0x0,
    ITEM_KIND_HERB = 0x1,
    ITEM_KIND_FRUIT = 0x2,
    ITEM_KIND_SEED = 0x3,
    ITEM_KIND_BALL = 0x4,
    ITEM_KIND_SCROLL = 0x5,
    ITEM_KIND_CRYSTAL = 0x6,
    ITEM_KIND_BELL = 0x7,
    ITEM_KIND_GLASSES = 0x8,
    ITEM_KIND_LOUPE = 0x9,
    ITEM_KIND_SAND = 0xa,
    ITEM_KIND_GIFT = 0xb,
    ITEM_KIND_GOODS = 0xc, /* goods such as meat and the collar */
    ITEM_KIND_TOWN_ITEM = 0xd, /* quest items and other things of the town */
    ITEM_KIND_COIN = 0xe,
    ITEM_KIND_SWORD = 0xf,
    ITEM_KIND_WAND = 0x10,
    ITEM_KIND_SHIELD = 0x11,
    ITEM_KIND_EGG = 0x12,
    ITEM_KIND_FAMILIAR = 0x13,
    ITEM_KIND_ELEVATOR = 0x14,
    ITEM_KIND_TRAP = 0x15,
    ITEM_KIND_SHOP_BUTTON = 0x16, /* the pay entry of the shop grid */
    ITEM_KIND_BUILDING = 0x17, /* prices and lists of the carpenter; the id is a town building */
    ITEM_KIND_FURNITURE = 0x18,
    ITEM_KIND_MEAL = 0x19, /* menu of the restaurant */
};

/* The id of an item counts within its kind: the same number is another item in another kind. Only the ids the code names
 * are listed. Names are the ones the game shows, unless the comment says otherwise. */

enum HerbId { /* ITEM_KIND_HERB */
              ITEM_MEDICINAL_HERB = 0x1,
              ITEM_HEALING_HERB = 0x8,
              ITEM_MEDICINAL_HERB_MAX_HP = 0xf, /* the game shows the same name as for 1; only this one raises the maximum of the HP */
};

enum FruitId { /* ITEM_KIND_FRUIT */
               ITEM_PITA_FRUIT = 0x1,
               ITEM_BIG_PITA_FRUIT = 0x2,
               ITEM_LEVA_FRUIT = 0x4,
};

enum SeedId { /* ITEM_KIND_SEED */
              ITEM_LIGHT_SEED = 0x5,
              ITEM_SEA_SEED = 0x6,
};

enum BallId { /* ITEM_KIND_BALL */
              ITEM_FIRE_BALL = 0x1,
              ITEM_ACID_RAIN_BALL = 0x11,
};

enum CrystalId { /* ITEM_KIND_CRYSTAL */
                 ITEM_WIND_CRYSTAL = 0x3,
};

enum BellId { /* ITEM_KIND_BELL */
              ITEM_HOLY_BELL = 0x1,
};

enum GiftId { /* ITEM_KIND_GIFT */
              ITEM_ROSES = 0x2,
              ITEM_TOY_DUCK = 0x5,
};

enum GoodsId { /* ITEM_KIND_GOODS */
               ITEM_BLUE_COLLAR = 0x4,
               ITEM_MEAT = 0x6,
               ITEM_SECOND_TOWER_KEY = 0x8, /* the game shows only a question mark: name from the code, which opens the second tower when it is carried */
};

enum TownItemId { /* ITEM_KIND_TOWN_ITEM */
                  ITEM_GURUS_POT = 0x1,
                  ITEM_WATER_MEDAL = 0x2,
                  ITEM_OCTOPUS_DUMPLINGS = 0x3,
                  ITEM_MUSIC_BOX = 0x4,
                  ITEM_EYE_GLASSES = 0x5,
                  ITEM_BLUE_CAPE = 0x6,
                  ITEM_CHAPPIE = 0x7,
};

enum CoinId { /* ITEM_KIND_COIN */
              ITEM_COPPER_COIN = 0x1,
              ITEM_SILVER_COIN = 0x2,
              ITEM_GOLD_COIN = 0x3,
};

enum SwordId { /* ITEM_KIND_SWORD */
               ITEM_GOLD_SWORD = 0x1,
               ITEM_COPPER_SWORD = 0x2,
               ITEM_FIRE_SWORD = 0x5,
               ITEM_BLIZZARD_SWORD = 0x6,
               ITEM_GULFWIND_SWORD = 0x7,
               ITEM_VITAL_SWORD = 0x8,
               ITEM_DARK_SWORD = 0x9,
               ITEM_SERAPHIM_SWORD_SCRIPTED = 0xb, /* the one that the Beldo scene equips; same name in the game as 0xc */
               ITEM_SERAPHIM_SWORD = 0xc, /* The town pickup check looks for this sword before setting F_guy_sword_pickup. */
               ITEM_TROLL_SWORD = 0xd, /* only a troll takes 0xd to 0xf */
               ITEM_HAMMER = 0xe,
               ITEM_BOW_GUN = 0xf,
};

enum WandId { /* ITEM_KIND_WAND */
              ITEM_TRAINED_WAND = 0x2,
              ITEM_LIFE_WAND = 0x3,
              ITEM_PARALYZE_WAND = 0x4,
              ITEM_MONEY_WAND = 0x5,
              ITEM_SCARLET_WAND = 0x6,
              ITEM_STREAM_WAND = 0x7,
              ITEM_GULF_WAND = 0x8,
              ITEM_SEAL_WAND = 0x9,
};

enum ShieldId { /* ITEM_KIND_SHIELD */
                ITEM_WOOD_SHIELD = 0x1,
                ITEM_LEATHER_SHIELD = 0x2,
                ITEM_MIRROR_SHIELD = 0x3,
                ITEM_DIAMOND_SHIELD = 0x7,
                ITEM_SCORCH_SHIELD = 0x8,
                ITEM_ICE_SHIELD = 0x9,
                ITEM_EARTH_SHIELD = 0xa,
                ITEM_LIVE_SHIELD = 0xb,
};

enum TrapId { /* ITEM_KIND_TRAP */
              TRAP_ID_CHAOS = 0x5,
              TRAP_ID_HOLY_LIGHT = 0x6, /* no name in the game; the Holy scroll puts it down */
              TRAP_ID_BOMB = 0x7,
              TRAP_ID_CRACK = 0xf,
              TRAP_ID_UPHEAVAL = 0x10,
              TRAP_ID_MONSTER_DEN = 0x13, /* no name in the game; one in each den of monsters */
};

enum FurnitureId { /* ITEM_KIND_FURNITURE */
                   ITEM_AURA_BIKE = 0x1c,
                   ITEM_AURA_BIKE_BOOSTER = 0x1d,
                   ITEM_REMOVE_ALL_FURNITURE = 0x20,
};

#endif
