#ifndef DUNGEON_LEVEL_MAP_CELL_FLAGS_H
#define DUNGEON_LEVEL_MAP_CELL_FLAGS_H

/* Flag halfword at +4 of a six-byte map cell. set_tile_flags_or_count_occupant adds occupants, update_map_cell_flags_with_item_limit
 * takes them away. TILE_SHOWS_NEIGHBOR_SIDES, TILE_CAN_FADE and TILE_FADE_WITH_HEIGHT are copied from the table of the tile kinds by
 * apply_tile_flags_to_rectangle. While a floor is generated the
 * halfword holds the numbers of generation_cell.h. */
enum TileFlags {
    TILE_SHOWS_NEIGHBOR_SIDES = 0x1, /* the map mesh draws the sides of the tiles around it in full; also set around some kinds and on solid edge blocks */
    TILE_HOLY_BEAM = 0x2, /* tile of the Holy Beam item: the actors' movement checks refuse it; the player's own check does not test it */
    TILE_CAN_FADE = 0x4, /* may stand between the camera and the player: the scan of the tiles in front marks it */
    TILE_FADE_WITH_HEIGHT = 0x8, /* with TILE_CAN_FADE: its height goes into the list of the marked tiles */
    TILE_MALICIOUS_LIGHT = 0x10, /* set by the Malicious Light item (apply_malicious_light_tile_item) */
    TILE_HAS_OBJECT = 0x20, /* floor object/fixed-marker occupancy; neighboring-tile blockage checks include this bit */
    TILE_CHECK_HEIGHT = 0x40, /* occupants may stand at another height, so an occupied tile is refused only after a height comparison; the map mesh ignores the neighbor's height */
    TILE_SEE_THROUGH = 0x80, /* marked by that scan: while blending is on, faces with a vertex above the view height are drawn translucent, unless their face flag 2 is set */
    TILE_PLAYER_SIDE_COUNT_MASK = 0x300, /* two-bit count of the occupants on the player's side; stops at 3 */
    TILE_HOVER_ONLY = 0x400, /* only hovering actors may enter; probably water: things put down here make sound 0x517, as sinking ones do in the town */
    TILE_HAS_ITEM = 0x800, /* ground item occupancy; clearing is deferred while at least two items still occupy the tile */
    TILE_OTHER_SIDE_COUNT_MASK = 0x3000, /* two-bit count of the other occupants; stops at 3 */
    TILE_OCCUPANT_COUNT_UNITS = 0x1100, /* one occupant in each of the two counts */
    TILE_OCCUPANT_COUNT_MASK = 0x3300, /* both counts: nonzero when anyone stands here */
    TILE_BLOCKED = 0x8000, /* nobody may enter */
    /* Tests that take several bits together. All three hold 0x4000 too, which has no name here. */
    TILE_NO_STEP_MASK = 0xF320, /* blocked, an object or an occupant */
    TILE_NO_SPAWN_MASK = 0xF720, /* the same and TILE_HOVER_ONLY */
    TILE_NO_ITEM_MASK = 0xFF20, /* the same and an item */
    TILE_FADE_MASK = 0x8C, /* the bits for the view through a tile; cleared when the ground of a tile is changed */
};

#endif
