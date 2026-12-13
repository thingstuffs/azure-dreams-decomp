#ifndef TOWN_SHOP_FLOATING_NUMBER_WIDGET_G00612_H
#define TOWN_SHOP_FLOATING_NUMBER_WIDGET_G00612_H

struct ObjectNodeHeader;
/* Floating number widget declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B41D8, CL:town/func_800B4200, CL:town/func_800B4298, CL:town/func_800B43B0, CL:town/func_800B4410. */

#include "common.h"
#include "shared/menu_display.h"
#include "engine/node/registration.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/item_menu.h"

/* The floating number widget's node body (create_floating_number_widget allocates the node, the
 * initializers below fill the body, lower_value_toward_target and refresh_money_display update it). Its display
 * part and the four further parts are linked into one draw chain; every part shares the body's display vector. */
typedef struct FloatingNumberWidgetBody {
    ObjectNodeHeader *owner; /* the creator's node (the shop or item menu), or null for the minigame displays */
    s32 target_x; /* the x position the display part eases toward; lower_value_toward_target also reads its low half */
    u8 *text_buffer; /* glyph buffer of the money text (refresh_money_display builds the glyphs at +0x48) */
    void *label_buffer; /* glyph buffer of the decoded label text */
    ItemMenuPartPosition display_position; /* 0x10: position block of display_part */
    ItemMenuDisplayPosition display_vector; /* 0x20: the display vector of every part */
    u8 pad_2C[0xC];
    ItemMenuPart display_part; /* 0x38: the part the node's sprite slot points at; next heads the chain of parts */
    ItemMenuPart *parts[4]; /* 0x48: the parts initialize_four_anchored_nodes links */
    ItemMenuPart part_records[4]; /* 0x58 */
    ItemMenuPartPosition part_positions[4]; /* 0x98 */
} FloatingNumberWidgetBody;

extern void refresh_money_display(FloatingNumberWidgetBody *widget);
extern void func_800B18F8(u8 *text_buffer);
extern s32 money_panel_heading_sprite_commands[4];
extern u8 money_label_text[16];
void init_display_blocks_at_position(ItemMenuPart *part, ItemMenuPartPosition *position,
                                     ItemMenuDisplayPosition *data, s32 x, s32 y);

extern void lower_value_toward_target(FloatingNumberWidgetBody *widget);
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Functions defined in this translation unit. */
void initialize_panel_content_and_positions(FloatingNumberWidgetBody *widget);
void store_pair_values(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 target_x);
void initialize_floating_number_widget_part(FloatingNumberWidgetBody *widget, ObjectNodeHeader *owner, s32 x, s32 y);
void initialize_four_anchored_nodes(FloatingNumberWidgetBody *widget);
ObjectNodeHeader *create_floating_number_widget(ObjectNodeHeader *owner, s32 x, s32 y);

#endif
