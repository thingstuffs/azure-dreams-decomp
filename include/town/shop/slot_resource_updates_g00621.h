#ifndef TOWN_SHOP_SLOT_RESOURCE_UPDATES_G00621_H
#define TOWN_SHOP_SLOT_RESOURCE_UPDATES_G00621_H
/* Update slot countdowns, choices, and resource colors: shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B6384, CL:town/func_800B63B8, CL:town/func_800B64A4. */

#include "common.h"
#include "shared/game_work.h"
#include "sdk/abs.h"

/* The slot loop advances its cursor from menu + 8, twelve bytes
 * behind the current choice_ticks element. */
typedef struct StorageChoiceCounter {
    u8 pad_00[12];
    s32 ticks;
} StorageChoiceCounter;

/* Functions defined in this translation unit. */
union SpriteColor;
void move_color_channels_toward_neutral(union SpriteColor *channels);
#include "town/shop.h"

/* The choice writer copies 16 bytes before selecting a packed color. */
typedef struct StorageChoiceColors {
    u8 bytes[16];
} StorageChoiceColors;

extern StorageChoiceColors storage_choice_template_values;

#endif
