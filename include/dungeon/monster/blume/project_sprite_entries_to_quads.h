#ifndef DUNGEON_OVL_DD9000_P03_H
#define DUNGEON_OVL_DD9000_P03_H

#include "common.h"
#include "slus/data.h"
/* Keep this bank's existing matrix return contract pending its own probe. */
#define RotMatrix __sdk_RotMatrix
#include "sdk/libgte.h"
#undef RotMatrix
#include "engine/graphics/sprite_packet.h"
#include "shared/game_work.h"
#include "shared/sprite_part_command.h"

extern void RotMatrix();
#endif
