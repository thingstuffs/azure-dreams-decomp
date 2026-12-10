#include "common.h"
#include "town/minigame.h"
#include "town/minigame/position.h"
#include "town/scene.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "slus.h"
#include "sdk/libgpu.h"

typedef struct CasinoNode CasinoNode;

/* The casino nodes: the display root, the spinning model and the payout digits. */
struct CasinoNode {
    ObjectNodeHeader header;
    union {
        TownEffect display;
        SpinPhaseWork main;
        MinigameTransitionObject digit;
    } body;
};

/* Builds the casino display: the betting model and three payout digits under
 * one display root, then saves the palette row the digits recolour. */
s32 initialize_casino_minigame(void)
{
    TownEffect *display = 0;
    RECT rect = casino_palette_rect_init;
    void *callback_data = D_80020014;
    CasinoNode *node;
    SpinPhaseWork *main;
    MinigameTransitionObject *digit;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    s32 index;

    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    initialize_minigame_display(casino_banner_glyph_buffer);
    set_resident_bit(0xA4);

    node = (CasinoNode *)allocate_flagged_object_node(2);
    if (node != 0) {
        display = &node->body.display;
        node->header.update_callback = update_betting_effect;
    }

    node = (CasinoNode *)allocate_flagged_object_node(0x136);
    display->child = &node->header;
    if (node != 0) {
        main = &node->body.main;
        register_node(&node->header, draw_linked_lit_meshes);
        position = node->header.position;
        sprite = node->header.sprite;
        node->header.update_callback = update_effect_position_spin_phases;
        main->owner = display;
        sprite->scale_x = ONE;
        sprite->scale_y = ONE;
        sprite->offset_x = ONE;
        sprite->depth_bias = 3;
        sprite->source = 45;
        sprite->clut = 0;
        sprite->flags = 0;
        sprite->tpage_abr = 0;
        sprite->angle_x = 0;
        sprite->angle_y = 0;
        sprite->angle_z = 0;
        sprite->frame_entry = 0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = 0x00808080;
        position->x.v = 0x03600000;
        position->y.v = 0x03600000;
        position->z.v = 0;
        main->target = *position;
        main->callback_data = callback_data;
        init_scene_node_mode_3(main->mode_record, &main->target, casino_main_model_bounds);
    }

    index = 2;
    do {
        node = (CasinoNode *)allocate_flagged_object_node(0x136);
        display->digit_nodes[index] = &node->header;
        if (node != 0) {
            register_node(&node->header, draw_linked_lit_meshes);
            digit = &node->body.digit;
            position = node->header.position;
            node->header.update_callback = update_minigame_transition;
            digit->owner = display;
            digit->index = index;
            sprite = node->header.sprite;
            sprite->clut = 0;
            sprite->flags = 0;
            sprite->tpage_abr = 0;
            sprite->angle_x = 0;
            sprite->angle_y = 0;
            sprite->angle_z = 0;
            sprite->frame_entry = 0;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->scale_x = ONE;
            sprite->scale_y = ONE;
            sprite->offset_x = ONE;
            sprite->color.word = 0x00808080;
            sprite->source = casino_digit_source_ids[digit->index];
            position->x.v = (index << 23) + 0x04600000;
            position->y.v = 0x03600000;
            position->z.v = 0;
            digit->callback_data = callback_data;
            init_scene_node_mode_3(digit->mode_record, position, casino_digit_bounds);
        }
        index--;
    } while (index >= 0);

    rect.x = 0x70;
    rect.y = 0x1C1;
    rect.w = 0x30;
    rect.h = 1;
    StoreImage(&rect, D_800245C8);
    DrawSync(0);
    return 0;
}
