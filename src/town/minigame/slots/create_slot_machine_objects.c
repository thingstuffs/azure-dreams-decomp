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

enum { SLOTS_LAST_REEL = 2 };
enum { SLOTS_OUTER_ROW_MIN_BET = 2 };




/* Create the slot machine, three reels, lever and five payline indicators, and save the palette and image row used
 * by the animation. */
void create_slot_machine_objects(void)
{
    RECT backup_rect;
    s32 child_index;
    ObjectNodeHeader *node;
    PairedIndicators *indicator;
    SlotReelBody *reel;
    SlotMachineBody *parent_state;
    const u8 *interaction_script;
    ObjectPosition *position;
    LitMeshSprite *mesh;
    SlotGaugeBody *lever;
    void (*reel_update)();

    parent_state = NULL;
    interaction_script = slot_machine_empty_interaction_script;
    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    initialize_minigame_display(slot_machine_banner_glyph_buffer);
    set_resident_bit(F_t_attack_enable);

    node = allocate_flagged_object_node(0x32);
    if (node != NULL) {
        parent_state = NODE_BODY(node);
        position = node->position;
        node->update_callback = process_slot_machine_state;
        position->x.v = WORLD_UNITS(0x460);
        position->y.v = WORLD_UNITS(0x360);
        parent_state->interaction_script = interaction_script;
        init_scene_node_mode_3(&parent_state->scene, position, slot_machine_trigger_bounds);
    }

    child_index = SLOTS_LAST_REEL;
    reel_update = update_slot_reel;
    do {
        node = allocate_flagged_object_node(NODE_SPRITE);
        /* BUG: Nothing here asks whether the parent was allocated. With the node pool exhausted, retail stores
         * through the null parent pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->reels[child_index] = (SlotReelNode *)node;
        if (node != NULL) {
            node->update_callback = reel_update;
            reel = NODE_BODY(node);
            reel->index = child_index;
            reel->machine = parent_state;
        }
        child_index--;
    } while (child_index >= 0);

    node = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (node != NULL) {
        lever = NODE_BODY(node);
        register_node(node, draw_linked_lit_meshes);
        node->update_callback = animate_slot_lever;
        position = node->position;
        mesh = (LitMeshSprite *)node->sprite;
        lever->machine = parent_state;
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
        position->x.v = WORLD_UNITS(0x440);
        position->y.v = WORLD_UNITS(0x2C0);
        position->z.v = 0;
        lever->interaction_script = interaction_script;
        init_scene_node_mode_3(&lever->scene, node->position, slot_machine_lit_mesh_bounds);
    }

    for (child_index = PAY_LINE_SECOND_HIGH; child_index >= 0; child_index--) {
        node = allocate_flagged_object_node(NODE_ANIMATION);
        if (node != NULL) {
            indicator = NODE_BODY(node);
            register_node(node, draw_depth_sorted_line_nodes);
            indicator->owner = parent_state;
            node->update_callback = update_slot_pay_line_indicators;
            indicator->pay_line = child_index;
            switch (child_index) {
            case PAY_LINE_MIDDLE:
                indicator->threshold = SLOTS_MIN_BET;
                break;
            case PAY_LINE_UPPER:
            case PAY_LINE_LOWER:
                indicator->threshold = SLOTS_OUTER_ROW_MIN_BET;
                break;
            case PAY_LINE_FIRST_HIGH:
            case PAY_LINE_SECOND_HIGH:
                indicator->threshold = SLOTS_MAX_BET;
                break;
            default:
                break;
            }
        }
    }

    backup_rect.x = 0x40;
    backup_rect.y = 0x1D0;
    backup_rect.w = JACKPOT_PAIR_COLORS;
    backup_rect.h = 1;
    StoreImage(&backup_rect, minigame_palette_backup);
    backup_rect.x = 0xC0;
    backup_rect.y = 0x1F8;
    backup_rect.w = JACKPOT_TRIO_COLORS;
    backup_rect.h = 1;
    StoreImage(&backup_rect, minigame_image_backup);
}
