#include "town/minigame/object_setup.h"
#include "shared/object_node.h"
#include "engine/menu.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/node.h"
#include "town/minigame.h"
#include "town/minigame/object.h"
#include "town/map/display_fade_g00643.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct {
    s32 word[2];
} __attribute__((packed)) Packed8;


extern Packed8 minigame_banner_entry_positions;
extern s32 text_sprite_builder_address[4];


/* Initializes display resources and creates rectangle and image objects. */
void initialize_minigame_display(void *context)
{
    Packed8 setup_words;
    ObjectNodeHeader *rect_obj;
    MenuLineBody *rect_data;
    ObjectNodeHeader *image_obj;
    MinigameTextValueObject *image_data;
    void *image_resource;

    setup_words = minigame_banner_entry_positions;
    create_positioned_callback_object(&setup_words, D_800223D8,
                  decode_fullwidth_text(context, minigame_display_banner_message_address, 0));
    create_positioned_callback_object((u8 *)&setup_words + 4, D_800223D8, banner_sprite_commands);

    rect_obj = allocate_flagged_object_node(1);
    if (rect_obj != NULL) {
        rect_data = NODE_BODY(rect_obj);
        rect_obj->update_callback = D_800223E0;
        register_node(rect_obj, build_menu_line_tile_packets);
        rect_data->panel.x = 0xB8;
        rect_data->panel.y = 0x14;
        rect_data->panel.width = 0x7C;
        rect_data->panel.height = 0x18;
        rect_data->panel.flags = 1;
        rect_data->panel.color = 0x402020;
    }

    image_obj = allocate_flagged_object_node(1);
    if (image_obj != NULL) {
        image_data = NODE_BODY(image_obj);
        image_obj->update_callback = D_800223E8;
        register_node(image_obj, text_sprite_builder_address);
        image_data->x = 0xF0;
        image_data->y = 0x20;
        image_data->scale_y = 3;
        image_resource = minigame_reward_total_text;
        image_data->scale_x = 0x7C80;
        image_data->color = 0x808080;
        image_data->text = image_resource;
    }
}
