#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

struct ObjectNodeHeader *find_lookable_ghosh(void) {
    return town_scene_root->services->psn_lookable_get(TOWN_PERSON_GHOSH);
}
