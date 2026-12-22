#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "shared/vector.h"
#include "shared/town_root.h"

/* Invokes the root callback and adjusts two object fields using signed offsets. */
void apply_position_offset_pair(void *offset_words)
{
    const SignedPair16 *offsets = offset_words;
    TownResourceContext *root;
    u16 second_offset;

    town_scene_root->services->callback_258(1);
    root = town_scene_root;
    root->position->x += offsets->x;
    second_offset = offsets->y;
    root->position->y += (s16)second_offset / 2 - 0x40;
}
