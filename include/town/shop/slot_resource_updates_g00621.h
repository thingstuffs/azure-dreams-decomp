#ifndef TOWN_SHOP_SLOT_RESOURCE_UPDATES_G00621_H
#define TOWN_SHOP_SLOT_RESOURCE_UPDATES_G00621_H
/* Cross, Triangle and Circle select slots 2-4. Wait four ticks before fading the selected color toward neutral. */

#include "common.h"
#include "shared/game_work.h"
#include "sdk/abs.h"

union SpriteColor;
void move_color_channels_toward_neutral(union SpriteColor *channels);
#include "town/shop.h"

/* The choice writer copies 16 bytes before selecting a packed color. */
typedef struct StorageChoiceColors {
    u8 color_bytes[16];
} StorageChoiceColors;

extern StorageChoiceColors storage_choice_template_values;

#endif
