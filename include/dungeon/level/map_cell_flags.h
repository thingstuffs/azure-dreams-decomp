#ifndef DUNGEON_LEVEL_MAP_CELL_FLAGS_H
#define DUNGEON_LEVEL_MAP_CELL_FLAGS_H

/* Flag halfword at +4 of a six-byte map cell. cycle_map_cell_flags adds occupants, update_map_cell_flags_with_item_limit
 * takes them away. Not named here: 1, 4, 8 (copied from the tile kind table by apply_tile_flags_to_rectangle), 0x10 (set by the
 * Malicious Light item) and 0x80; the map mesh tests 1, 0x40 and 0x80. While a floor is generated, 0x100 and 0x200 alone mark
 * tiles already visited. */
enum TileFlags {
    TILE_HOLY_BEAM = 0x2, /* tile of the Holy Beam item: the actors' movement checks refuse it; the player's own check does not test it */
    TILE_HAS_OBJECT = 0x20, /* floor object/fixed-marker occupancy; neighboring-tile blockage checks include this bit */
    TILE_CHECK_HEIGHT = 0x40, /* occupants may stand at another height, so an occupied tile is refused only after a height comparison; the map mesh ignores the neighbor's height */
    TILE_PLAYER_SIDE_COUNT_MASK = 0x300, /* two-bit count of the occupants on the player's side; stops at 3 */
    TILE_HOVER_ONLY = 0x400, /* only hovering actors may enter; probably water: things put down here make sound 0x517, as sinking ones do in the town */
    TILE_HAS_ITEM = 0x800, /* ground item occupancy; clearing is deferred while at least two items still occupy the tile */
    TILE_OTHER_SIDE_COUNT_MASK = 0x3000, /* two-bit count of the other occupants; stops at 3 */
    TILE_OCCUPANT_COUNT_UNITS = 0x1100, /* one occupant in each of the two counts */
    TILE_OCCUPANT_COUNT_MASK = 0x3300, /* both counts: nonzero when anyone stands here */
    TILE_BLOCKED = 0x8000, /* nobody may enter */
};

#endif
