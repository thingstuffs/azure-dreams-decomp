#ifndef SHARED_DUNGEON_IMAGE_BUFFER_H
#define SHARED_DUNGEON_IMAGE_BUFFER_H
#include "common.h"
#include "dungeon/effect/trap.h"
#include "dungeon/level/monster_spawn.h"
#include "engine/texture/sprite_part_list.h"
/* The floor's monster spawn tables (load_floor_spawn_tables reads one sector). */
typedef struct FloorSpawnTables {
    /* 0x00 */ FloorMonsterSpawn spawn_table[16];
    /* 0x20 */ u8 species_pool[0x20];
    /* 0x40 */ u8 generation_track_variant;
} FloorSpawnTables;

enum { BOMB_TRAP_NODES = 5 }; /* the timer of an explosion and its four rays */

/* The load area of the dungeon.
 * UNION: the load that filled the area last decides. A sprite sheet: register_and_upload_three_slot_sprite_resource uploads the one that is here,
 * register_and_upload_sprite_resource the one at sprite_resource_image_buffer, which points here except while a replacement loads
 * its new familiar. Or the spawn tables of the floor, which load_floor_spawn_tables copies out at once. Or, as bytes, the
 * image pack of a monster's second scene: select_record_entry_and_value reads a record at an offset the monster files add.
 * Or the nodes of the bomb traps: for each explosion the timer first, then its four rays (create_bomb_trap_explosion). */
typedef union DungeonLoadArea {
    SpriteSheetImage sheet;
    FloorSpawnTables spawn_tables;
    u8 image_pack[sizeof(SpriteSheetImage)];
    FivePartTargetEffectRecord trap_nodes[BOMB_TRAP_NODES]; /* of the first explosion; the next ones follow */
} DungeonLoadArea;

extern DungeonLoadArea dungeon_resource_buffer;
#endif
