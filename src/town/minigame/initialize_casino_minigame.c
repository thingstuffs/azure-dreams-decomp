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
    ObjectNodeHeader *node;
    SpinPhaseWork *main;
    MinigameTransitionObject *digit;
    ObjectPosition *position;
    LitMeshSprite *mesh;
    s32 index;

    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    initialize_minigame_display(casino_banner_glyph_buffer);
    set_resident_bit(0xA4);

    node = allocate_flagged_object_node(2);
    if (node != 0) {
        CasinoNode *root = (CasinoNode *)node;

        display = &root->body.display;
        root->header.update_callback = update_betting_effect;
    }

    node = allocate_flagged_object_node(0x136);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null display pointer
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    display->child = node;
    if (node != 0) {
        main = NODE_BODY(node);
        register_node(node, draw_linked_lit_meshes);
        position = node->position;
        mesh = (LitMeshSprite *)node->sprite;
        node->update_callback = update_effect_position_spin_phases;
        main->owner = display;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->depth_bias = 3;
        mesh->mesh_index = 45;
        mesh->clut = 0;
        mesh->flags = 0;
        mesh->tpage_abr = 0;
        mesh->rotation[0] = 0;
        mesh->rotation[1] = 0;
        mesh->rotation[2] = 0;
        mesh->frame_entry = 0;
        mesh->frame_index = 0;
        mesh->frame_ticks = 0;
        mesh->color.word = 0x00808080;
        position->x.v = 0x03600000;
        position->y.v = 0x03600000;
        position->z.v = 0;
        main->target = *position;
        main->callback_data = callback_data;
        init_scene_node_mode_3(main->mode_record, &main->target, casino_main_model_bounds);
    }

    index = 2;
    do {
        node = allocate_flagged_object_node(0x136);
        display->digit_nodes[index] = node;
        if (node != 0) {
            register_node(node, draw_linked_lit_meshes);
            digit = NODE_BODY(node);
            position = node->position;
            node->update_callback = update_minigame_transition;
            digit->owner = display;
            digit->index = index;
            mesh = (LitMeshSprite *)node->sprite;
            mesh->clut = 0;
            mesh->flags = 0;
            mesh->tpage_abr = 0;
            mesh->rotation[0] = 0;
            mesh->rotation[1] = 0;
            mesh->rotation[2] = 0;
            mesh->frame_entry = 0;
            mesh->frame_index = 0;
            mesh->frame_ticks = 0;
            mesh->scale[0] = ONE;
            mesh->scale[1] = ONE;
            mesh->scale[2] = ONE;
            mesh->color.word = 0x00808080;
            mesh->mesh_index = casino_digit_source_ids[digit->index];
            position->x.v = (index << 23) + 0x04600000;
            position->y.v = 0x03600000;
            position->z.v = 0;
            digit->callback_data = callback_data;
            init_scene_node_mode_3(&digit->scene, position, casino_digit_bounds);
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
