#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "shared/vector.h"
#include "shared/town_root.h"

/* Invokes the root callback and adjusts two object fields using signed offsets. */
void apply_position_offset_pair(SignedPair16 *offsets)
{
    TownResourceContext *root;
    s16 second_offset;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
    root = town_scene_root;
    root->position->x += offsets->x;
    second_offset = offsets->y;
    root->position->y += second_offset / 2 - 0x40;
}
