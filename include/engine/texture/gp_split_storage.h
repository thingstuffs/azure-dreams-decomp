#ifndef SLUS_GP_SPLIT_STORAGE_H
#define SLUS_GP_SPLIT_STORAGE_H

#include "common.h"
#include "shared/game_work.h"




/* Cursors for packing images into video memory: assign_sprite_pack_position advances them and starts them again in each
 * new frame. */

extern u16 sprite_pack_x_cursor;
extern u16 sprite_pack_y_cursor;
extern u16 sprite_pack_max_x_step;

#endif
