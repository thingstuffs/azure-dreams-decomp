#include "dungeon/monster/saber.h"

/* Tile step for each of the eight facings. */
const EffectDirectionOffsets saber_direction_tile_offsets __attribute__((aligned(4))) = {{
    {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
}};
