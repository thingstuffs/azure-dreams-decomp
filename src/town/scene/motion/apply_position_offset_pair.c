#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/motion.h"
#include "shared/town_root.h"





/* Invokes the root callback and adjusts two object fields using signed offsets. */
#include "town/scene.h"

void apply_position_offset_pair(void *offsets)
{
    Rec_D_80016000 *root;
    u16 second_offset;

    town_scene_root->services->callback_258(1);
    root = town_scene_root;
    root->position->x += *(s16 *)offsets;
    second_offset = *(u16 *)((u8 *)offsets + 2);
    root->position->y += (s16)second_offset / 2 - 0x40;
}
