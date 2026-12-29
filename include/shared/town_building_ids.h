#ifndef SHARED_TOWN_BUILDING_IDS_H
#define SHARED_TOWN_BUILDING_IDS_H

/* Numbers of GameState.building_slots[lot][0 = finished, 1 = being built]. Only what the code names is listed. */

/* What stands on a lot: index of town_building_records, id of ITEM_KIND_BUILDING. Names as the game shows them, unless said. */
enum TownBuildingId {
    TOWN_BUILDING_PLAYER_HOME = 0x1, /* name from the code: the first rank of the home */
    TOWN_BUILDING_PLAYER_HOME_EXPANDED = 0x2,
    TOWN_BUILDING_PLAYER_HOME_EXPANDED_2 = 0x3,
    TOWN_BUILDING_FOUNTAIN = 0x5,
    TOWN_BUILDING_CASINO = 0x6,
    TOWN_BUILDING_LIBRARY = 0x7,
    TOWN_BUILDING_GYM = 0x8,
    TOWN_BUILDING_ARCADE = 0x9,
    TOWN_BUILDING_CIRCUIT = 0xa,
    TOWN_BUILDING_THEATER = 0xb,
    TOWN_BUILDING_BOWLING_ALLEY = 0xc,
    TOWN_BUILDING_CLINIC = 0xf, /* name from the dialogue inside; it stands where the hospital is built later */
    TOWN_BUILDING_HOSPITAL = 0x10,
    TOWN_BUILDING_TEMPLE = 0x12,
    TOWN_BUILDING_MONSTER_HUT = 0x25, /* name from the code: the first size, for 4 familiars; a new game starts with it. The next four hold 9, 16, 36 and 64 */
    TOWN_BUILDING_HUT = 0x26,
    TOWN_BUILDING_HUT_2 = 0x27,
    TOWN_BUILDING_HUT_3 = 0x28,
    TOWN_BUILDING_HUT_4 = 0x29,
    /* Lower bound for vacant-lot candidates when listing sites for a building. */
    TOWN_BUILDING_FIRST_VACANT_LOT = 0x2d,
    TOWN_BUILDING_CLOSED_LOT = 0x30, /* name from the code: the lot that both land lists leave out */
};

/* Places of the town, named after what the code builds there. */
enum TownLotId {
    TOWN_LOT_CIRCUIT = 1,
    TOWN_LOT_TEMPLE = 2,
    TOWN_LOT_PLAYER_HOME = 11,
    TOWN_LOT_FOUNTAIN = 16,
    TOWN_LOT_HOSPITAL = 17,
    TOWN_LOT_LIBRARY = 18,
    TOWN_LOT_VIVIAN_WALK = 31, /* The building on this lot affects Vivian's outing. */
    TOWN_LOT_MONSTER_HUT = 33,
};

#endif
