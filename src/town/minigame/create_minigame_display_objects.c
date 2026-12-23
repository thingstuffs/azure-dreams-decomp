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


extern const u8 slot_machine_empty_interaction_script[];


/* Creates parent and child display objects and uploads their graphics data. */
void create_minigame_display_objects(void)
{
    RECT upload_rect;
    s32 child_index;
    ObjectNodeHeader *node;
    PairedIndicators *indicator;
    MinigameDisplayObjectsBody *reel;
    SlotMachineBody *parent_state;
    const u8 *interaction_script;
    ObjectPosition *prim;
    SpriteFrameState *draw_state;
    MinigameGaugeBody *gauge;
    void (*child_script)();
    u32 neutral_color;

    parent_state = NULL;
    interaction_script = slot_machine_empty_interaction_script;
    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    initialize_minigame_display(slot_machine_banner_glyph_buffer);
    set_resident_bit(0xA4);

    node = allocate_flagged_object_node(0x32);
    if (node != NULL) {
        parent_state = NODE_BODY(node);
        prim = node->position;
        node->update_callback = process_slot_machine_state;
        prim->x.v = 0x04600000;
        prim->y.v = 0x03600000;
        parent_state->interaction_script = interaction_script;
        init_scene_node_mode_3(&parent_state->scene, prim, slot_machine_trigger_bounds);
    }

    child_index = 2;
    child_script = update_minigame_scroll;
    do {
        node = allocate_flagged_object_node(2);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->reels[child_index] = node;
        if (node != NULL) {
            node->update_callback = child_script;
            reel = NODE_BODY(node);
            reel->column = child_index;
            reel->parent = parent_state;
        }
        child_index--;
    } while (child_index >= 0);

    node = allocate_flagged_object_node(0x136);
    if (node != NULL) {
        gauge = NODE_BODY(node);
        register_node(node, draw_linked_lit_meshes);
        neutral_color = 0x00808080;
        node->update_callback = update_minigame_rise_decay;
        prim = node->position;
        draw_state = node->sprite;
        gauge->machine = parent_state;
        draw_state->scale_x = ONE;
        draw_state->scale_y = ONE;
        draw_state->offset_x = 0x1000;
        draw_state->source = 0x2C;
        draw_state->clut = 0;
        draw_state->flags = 0;
        draw_state->tpage_abr = 0;
        draw_state->angle_x = 0;
        draw_state->angle_y = 0;
        draw_state->angle_z = 0;
        draw_state->frame_entry = 0;
        draw_state->frame_index = 0;
        draw_state->frame_ticks = 0;
        draw_state = (u8 *)&draw_state->color.word;
        draw_state->frame_entry = neutral_color;
        prim->x.v = 0x04400000;
        prim->y.v = 0x02C00000;
        prim->z.v = 0;
        gauge->interaction_script = interaction_script;
        init_scene_node_mode_3(&gauge->scene, node->position, slot_machine_lit_mesh_bounds);
    }

    for (child_index = 4; child_index >= 0; child_index--) {
        node = allocate_flagged_object_node(0x100);
        if (node != NULL) {
            indicator = NODE_BODY(node);
            register_node(node, draw_depth_sorted_line_nodes);
            indicator->owner = parent_state;
            node->update_callback = update_minigame_child_positions;
            indicator->kind = child_index;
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
