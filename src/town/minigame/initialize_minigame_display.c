#include "town/minigame/object_setup.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "engine/menu.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/node.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/map/display_fade_g00643.h"
#include "main/data.h"
#include "engine/text.h"


/* Initializes display resources and creates rectangle and image objects. */
void initialize_minigame_display(SpritePartTexture *glyphs)
{
    TownBannerPositions banner_positions = { { 316, 152 }, { 240, 16 } };
    ObjectNodeHeader *rect_obj;
    MenuLineBody *rect_data;
    ObjectNodeHeader *label_node;
    TextGlyphBody *label;
    void *reward_text;

    create_positioned_callback_object(&banner_positions.text, noop_minigame_display_callback,
                  &decode_fullwidth_text(glyphs, minigame_display_banner_message_address, GLYPH_BASE_STYLE)->part);
    create_positioned_callback_object(&banner_positions.sprite, noop_minigame_display_callback, banner_sprite_commands);

    rect_obj = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (rect_obj != NULL) {
        rect_data = NODE_BODY(rect_obj);
        rect_obj->update_callback = D_800223E0;
        register_node(rect_obj, build_menu_line_tile_packets);
        rect_data->panel.x = 0xB8;
        rect_data->panel.y = 0x14;
        rect_data->panel.width = 0x7C;
        rect_data->panel.height = 0x18;
        rect_data->panel.flags = MENU_LINE_SEMI_TRANS;
        rect_data->panel.color = 0x402020;
    }

    label_node = allocate_flagged_object_node(NODE_PLAIN_SPRITE);
    if (label_node != NULL) {
        label = NODE_BODY(label_node);
        label_node->update_callback = format_pickup_reward_total;
        register_node(label_node, build_text_glyph_sprites);
        label->x = 0xF0;
        label->y = 0x20;
        label->blend_mode = BLEND_RATE_ADD_QUARTER;
        reward_text = minigame_reward_total_text;
        label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
        label->color = COLOR_NEUTRAL;
        label->text = reward_text;
    }
}
