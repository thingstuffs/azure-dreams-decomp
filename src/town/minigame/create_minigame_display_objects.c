#include "script_symbols.h"
#include "town/minigame/object_setup.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/vector.h"
#include "town/minigame.h"
#include "town/paired_indicators.h"
#include "engine/runtime.h"
#include "slus.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "town/scene/list_setup.h"
#include "town/minigame/state.h"
#include "town/data.h"
#include "engine/node/registration.h"
#include "script_symbols.h"




/* Creates the slot machine, its three reels, its gauge and its five indicators, and saves the palette and the image
 * row that its animation changes in video memory. */
void create_slot_machine_objects(void)
{
    RECT upload_rect;
    s32 child_index;
    ObjectNodeHeader *node;
    PairedIndicators *indicator;
    SlotReelBody *reel;
    SlotMachineBody *parent_state;
    const u8 *interaction_script;
    ObjectPosition *prim;
    LitMeshSprite *mesh;
    MinigameGaugeBody *gauge;
    void (*child_script)();

    parent_state = NULL;
    interaction_script = slot_machine_empty_interaction_script;
    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    initialize_minigame_display(slot_machine_banner_glyph_buffer);
    set_resident_bit(F_t_attack_enable);

    node = allocate_flagged_object_node(0x32);
    if (node != NULL) {
        parent_state = NODE_BODY(node);
        prim = node->position;
        node->update_callback = process_slot_machine_state;
        prim->x.v = WORLD_UNITS(0x460);
        prim->y.v = WORLD_UNITS(0x360);
        parent_state->interaction_script = interaction_script;
        init_scene_node_mode_3(&parent_state->scene, prim, slot_machine_trigger_bounds);
    }

    child_index = 2;
    child_script = update_slot_reel;
    do {
        node = allocate_flagged_object_node(NODE_SPRITE);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->reels[child_index] = (SlotReelNode *)node;
        if (node != NULL) {
            node->update_callback = child_script;
            reel = NODE_BODY(node);
            reel->index = child_index;
            reel->machine = parent_state;
        }
        child_index--;
    } while (child_index >= 0);

    node = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (node != NULL) {
        gauge = NODE_BODY(node);
        register_node(node, draw_linked_lit_meshes);
        node->update_callback = animate_slot_lever;
        prim = node->position;
        mesh = (LitMeshSprite *)node->sprite;
        gauge->machine = parent_state;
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
        mesh->mesh_index = 0x2C;
        mesh->color.word = COLOR_NEUTRAL;
        prim->x.v = WORLD_UNITS(0x440);
        prim->y.v = WORLD_UNITS(0x2C0);
        prim->z.v = 0;
        gauge->interaction_script = interaction_script;
        init_scene_node_mode_3(&gauge->scene, node->position, slot_machine_lit_mesh_bounds);
    }

    for (child_index = 4; child_index >= 0; child_index--) {
        node = allocate_flagged_object_node(NODE_ANIMATION);
        if (node != NULL) {
            indicator = NODE_BODY(node);
            register_node(node, draw_depth_sorted_line_nodes);
            indicator->owner = parent_state;
            node->update_callback = update_slot_pay_line_indicators;
            indicator->pay_line = child_index;
            switch (child_index) {
            case 0:
                indicator->threshold = 1;
                break;
            case 1:
            case 2:
                indicator->threshold = 2;
                break;
            case 3:
            case 4:
                indicator->threshold = 3;
                break;
            default:
                break;
            }
        }
    }

    upload_rect.x = 0x40;
    upload_rect.y = 0x1D0;
    upload_rect.w = 0x20;
    upload_rect.h = 1;
    StoreImage(&upload_rect, minigame_palette_backup);
    upload_rect.x = 0xC0;
    upload_rect.y = 0x1F8;
    upload_rect.w = 0x30;
    upload_rect.h = 1;
    StoreImage(&upload_rect, minigame_image_backup);
}
