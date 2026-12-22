#ifndef TOWN_SHOP_DISPLAY_TEMPLATE_DATA_H
#define TOWN_SHOP_DISPLAY_TEMPLATE_DATA_H

#include "shared/sprite_part_command.h"

/* The renderer walks twelve-byte commands. The short and long strips
 * share a final command whose first byte has bit 7 set. */
typedef struct {
    SpritePartTexture command;
} __attribute__((packed)) ShopDisplayTemplateBlock;

typedef struct {
    SpritePartTexture commands[2];
} __attribute__((packed)) ShopDisplayPair;

typedef struct {
    SpritePartTexture commands[4];
} __attribute__((packed)) ShopDisplayQuad;

typedef struct {
    ShopDisplayPair strip;
    ShopDisplayTemplateBlock end;
} ShopDisplayShortList;

typedef struct {
    ShopDisplayQuad strip;
    ShopDisplayTemplateBlock end;
} ShopDisplayLongList;

extern ShopDisplayPair shop_short_strip_sprite_commands;
extern ShopDisplayQuad shop_long_strip_sprite_commands;

/* The second 12-byte display template at 0x800D16D8. */
extern ShopDisplayTemplateBlock shop_second_display_template;

#endif
