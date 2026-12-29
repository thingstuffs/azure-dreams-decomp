#ifndef DUNGEON_LEVEL_FLOOR_FLAGS_H
#define DUNGEON_LEVEL_FLOOR_FLAGS_H

/* Reveal requests in dungeon_floor_flags. The item handlers announce the
 * revealed object type; draw_floor_map_dots consumes these requests. */
enum DungeonFloorFlags {
    FLOOR_REVEAL_ELEVATOR = 0x100,
    FLOOR_REVEAL_ITEMS = 0x200,
    FLOOR_REVEAL_TRAPS = 0x800,
    FLOOR_REDRAW_CELLS = 0x1000, /* Redraw the map cells before drawing the dots, then leave the request cleared */
    FLOOR_REVEAL_MONSTERS = 0x400,
    FLOOR_ELEVATOR_VISIBLE = 0x1,
    FLOOR_ITEMS_VISIBLE = 0x2,
    FLOOR_MONSTERS_VISIBLE = 0x4,
    FLOOR_TRAPS_VISIBLE = 0x8,
    FLOOR_CELLS_VISIBLE = 0x10, /* Mark the floor cells as revealed when the map marker finishes */
    FLOOR_CAMERA_REFRESH = 0x40, /* the turn controller sets the camera anew */
    FLOOR_MAP_VIEW_CREATED = 0x80, /* the object that draws the map view exists */
    FLOOR_MAP_VIEW_HIDDEN = 0x2000, /* the map view shrinks to nothing and comes back when this is cleared: a menu, a command or a teleport is running */
    FLOOR_CAMERA_LOCKED = 0x40000, /* the pad does not turn the camera */
    FLOOR_NO_LANDING_SOUND = 0x80000, /* a trap is moving the terrain: the player's landings make no sound */
    FLOOR_LEVEL_UP_PENDING = 0x100000, /* an actor's level-up waits for the end of the turn */
    FLOOR_MENU_BLOCKED = 0x200000, /* a script keeps the player from opening the menu */
    /* Prevent a second collapse trigger after the turn or log limit is reached */
    FLOOR_COLLAPSE_TRIGGERED = 0x400000,
    /* Scripted and boss floors can suppress random monster spawns, action recording and monster den placement. */
    FLOOR_NO_SPAWNS = 0x10000000,
    FLOOR_CAN_FLATTEN = 0x20000000, /* set for generated floors, clear for prepared ones: an item may flatten the terrain */
    FLOOR_MAP_VIEW_HOLD = 0x800000,
    FLOOR_MAP_BACKDROP = 0x1000000, /* the map view fills the screen: the scene behind it darkens to black; cleared, the scene is back */
    FLOOR_SCENE_COVERED = 0x2000000, /* the scene is fully black: only a few draw routines still run */
    FLOOR_PLAYER_SURVIVES = 0x8000000, /* boss scripts: a blow leaves the player at least 1 HP */
};

#define FLOOR_GROUND_LOWERED 0x40000000 /* a trap has lowered the ground around it, until it is back at its height; no second one starts meanwhile */
#define FLOOR_GROUND_RAISED 0x80000000 /* a trap has raised the ground around it, until it is back at its height; no second one starts meanwhile; a macro keeps the unsigned type */

/* Four floor features populated by layout generation and read by map markers.
 * Kind 2 is an elevator; x/y are map tiles and height is the stored floor height. */
typedef struct DungeonFloorMarker {
    short kind;
    short x;
    short y;
    short height;
} DungeonFloorMarker;

extern DungeonFloorMarker dungeon_floor_marker_entries[4];

/* DungeonFloorMarker.kind. */
enum FloorMarkerKind {
    FLOOR_MARKER_NONE = 0, /* An unused marker ends the search. A failed tile lookup returns this value */
    FLOOR_MARKER_ELEVATOR = 2, /* elevator */
    FLOOR_MARKER_WAY_OUT = 3, /* leads out of the tower; only the ready-made floors have it */
    FLOOR_MARKER_SECOND_TOWER = 4, /* way into the second tower */
};

#endif
