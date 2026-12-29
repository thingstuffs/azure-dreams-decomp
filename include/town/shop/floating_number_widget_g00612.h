#ifndef TOWN_SHOP_FLOATING_NUMBER_WIDGET_G00612_H
#define TOWN_SHOP_FLOATING_NUMBER_WIDGET_G00612_H

struct ObjectNodeHeader;
/* Floating number widget declarations. */

#include "common.h"
#include "shared/menu_display.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"
#include "engine/node/registration.h"
#include "town/shop/display_objects.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"

/* The 0xCC-byte packet buffer: the panel behind the number, then the glyphs of the money text. */
typedef struct FloatingNumberPackets {
    PanelRectangleCommands frame;
    SpritePartTexture money_text[11];
} FloatingNumberPackets;

/* The floating number widget's node body (create_floating_number_widget allocates the node, the
 * initializers below fill the body, lower_value_toward_target and refresh_money_display update it). Its display
 * part and the four further parts are linked into one draw chain; every part shares the body's display vector. */
typedef struct FloatingNumberWidgetBody {
    ObjectNodeHeader *owner; /* the creator's node (the shop or item menu), or null for the minigame displays */
    s32 target_x; /* the x position the display part eases toward */
    FloatingNumberPackets *text_buffer; /* panel frame and money text */
    void *label_buffer; /* glyph buffer of the decoded label text */
    MenuDisplayBlock display_block; /* 0x10: position block of display_part */
    ItemMenuDisplayPosition display_vector; /* 0x20: the display vector of every part */
    u8 pad_2C[0xC];
    ItemMenuPart display_part; /* 0x38: the part the node's sprite slot points at; next heads the chain of parts */
    ItemMenuPart *parts[4]; /* 0x48: the parts link_save_heading_draw_nodes chains */
    ItemMenuPart part_records[4]; /* 0x58 */
    MenuDisplayBlock part_blocks[4]; /* 0x98 */
} FloatingNumberWidgetBody;

/* FloatingNumberWidgetBody.parts holds the components of the money display. */
enum MoneyWidgetPart {
    MONEY_WIDGET_HEADING = 0, /* Draw the heading sprite */
    MONEY_WIDGET_FRAME = 1, /* Draw the frame behind the money amount */
    MONEY_WIDGET_AMOUNT = 2, /* Refresh the formatted town money and gold suffix */
    MONEY_WIDGET_LABEL = 3, /* Display the decoded money label */
};

extern void refresh_money_display(FloatingNumberWidgetBody *widget);
extern void func_800B18F8(PanelRectangleCommands *panel);
extern s32 money_panel_heading_sprite_commands[4];
extern u8 money_label_text[16];
void init_display_blocks_at_position(ItemMenuPart *part, MenuDisplayBlock *block,
                                     ItemMenuDisplayPosition *display_position, s32 x, MenuPartCoordinate y_arg);

extern void lower_value_toward_target(FloatingNumberWidgetBody *widget);
#include "dungeon/menu/object_table_initialization_g00375.h"

void initialize_panel_content_and_positions(FloatingNumberWidgetBody *widget);
void set_widget_owner_and_target_x(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 target_x);
void initialize_floating_number_widget_part(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 x, s32 y);
void initialize_four_anchored_nodes(FloatingNumberWidgetBody *widget);

#endif
