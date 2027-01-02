#ifndef TOWN_DEVKIT_MODE_H
#define TOWN_DEVKIT_MODE_H

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/devkit/runtime_callback_owner_data.h"

/* Two of the seven variable words behind the script of an image (0x12EC to 0x1304), linked at 0x12F0 and 0x12F4. Like
 * every address in the script they count from the start of the image, so their users add the load address
 * (OvWork.image_base). */
extern s32 script_building_price; /* the script fills it from call 20, get_item_buy_money, and prints it as so many G */
extern s32 script_building_id; /* the script passes it to 18, CheckBuildBuildingLandNo, and 19, BuildLandBuilding */
extern DungeonItemEntry devkit_kind_lookup_key;

void set_overlay_mode_to_nine(void);

#endif
