#ifndef DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_G00351_H
#define DUNGEON_LEVEL_TERRAIN_SURFACE_HEIGHT_G00351_H
/* Terrain surface height shared declarations. */

#include "common.h"
#include "shared/scratchpad.h"
#include "shared/game_work.h"
#include "dungeon/level.h"

/* Map face record used by the terrain-height query, separate from a GPU command packet.
 * The loaded cell face list owns the record. */
typedef struct {
    u16 v0; /* first vertex index into MapGrid.vertices */
    u16 v1; /* second vertex index into MapGrid.vertices */
    u16 v2; /* vertex index loaded into the fourth corner of the containment test */
    u16 v3; /* vertex index loaded into the third corner of the containment test */
    u8 pad08[8];
    u16 next; /* surface-normal index into MapGrid.surface_planes */
    u8 pad12[4];
    u8 kind; /* face encoding; high nibble changes the stride when low nibble is 1 */
    s8 flags; /* bit 0 skips the face; bit 7 ends the low-nibble-1 face list */
} Primitive;

/* Functions defined in this file. */
/* The result is the sign-extended terrain-height halfword. */
s32 is_point_in_quad(TerrainQueryScratch *poly);

#endif
