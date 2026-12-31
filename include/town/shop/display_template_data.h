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

/* The strips a storage menu builds, in regions of 0x48 bytes: one frame shared by its five commands, then parts 30 and
 * 31. */
typedef struct StorageMenuStrips {
    /* 0x00 */ ShopDisplayShortList short_list; /* the frame of each command (parts 0 to 4) */
    /* 0x24 */ u8 pad_24[0x24];
    /* 0x48 */ ShopDisplayLongList long_list; /* part 30 */
    /* 0x84 */ u8 pad_84[0xC];
    /* 0x90 */ SpritePartTexture part_31[6]; /* filled by copy_display_template_blocks_b */
} StorageMenuStrips;

extern ShopDisplayPair shop_short_strip_sprite_commands;
extern ShopDisplayQuad shop_long_strip_sprite_commands;

/* The command that ends both the short and the long shop strip. */
extern ShopDisplayTemplateBlock shop_strip_end_template;

#endif
