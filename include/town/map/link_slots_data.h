#ifndef TOWN_MAP_LINK_SLOTS_DATA_H
#define TOWN_MAP_LINK_SLOTS_DATA_H

#include "common.h"

/* Values of TownMapBody.type_id. */
enum TownMapObjectType {
    TOWN_MAP_CONTROL = 0, /* The main map object handles zoom, confirmation and cancellation after a delay */
    /* Animate the marker and follow the player's tile coordinates relative to the map origin */
    TOWN_MAP_PLAYER_MARKER = 9,
    /* Cycle through places with wrapping, display the selected text and move the cursor to the building */
    TOWN_MAP_PLACE_CURSOR = 10,
    /* Allocate eleven object and model pairs and initialize IDs zero through ten only if all succeed */
    TOWN_MAP_OBJECT_COUNT = 11,
};

/* Linked town-map object slots at 0x800CFC2C. */
extern s8 town_map_link_slots[TOWN_MAP_OBJECT_COUNT];

#endif
