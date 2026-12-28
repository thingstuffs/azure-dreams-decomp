#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "shared/record_ptrs.h"

/* Call the town service anyone_now_pos_get for the player. */
void call_scene_service_one(void)
{
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
}
