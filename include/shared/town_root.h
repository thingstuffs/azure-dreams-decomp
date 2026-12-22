#ifndef SHARED_TOWN_ROOT_H
#define SHARED_TOWN_ROOT_H

#include "shared/town_services.h"
#include "shared/town_state.h"
#include "shared/town_pointees.h"
#include "shared/resident_resources.h"

/* The resident block at 0x80010000 as town code walks it from its base address: the save image, then the word at
 * +0x6000 that town_scene_root names (the root of the loaded town scene).  Readers that already hold the block base
 * load the root through it. */
typedef struct TownResidentPage {
    /* 0x0000 */ unsigned char save_image[0x6000];
    /* 0x6000 */ TownResourceContext *scene_root;
} TownResidentPage;

#endif
