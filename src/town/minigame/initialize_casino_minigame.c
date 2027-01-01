#include "script_symbols.h"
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
#include "town/data.h"
#include "script_symbols.h"

/* Builds the wheel of fortune: its controller, the wheel and the three fields to bet on, then backs up a palette
 * row. Returns 0. */
s32 create_casino_minigame(void) {
    BettingGame *bet_effect = NULL;
    RECT rect = { 112, 449, 48, 1 };
    const u8 *interaction_script = casino_empty_interaction_script;
    ObjectNodeHeader *node;
    BettingWheel *wheel;
    BettingPanel *panel;
    ObjectPosition *position;
    LitMeshSprite *mesh;
    s32 index;

    noop_display_setup_hook();
    pickup_reward_total[0] = 0;
    create_minigame_display(casino_banner_glyph_buffer);
    set_resident_bit(F_t_attack_enable);

    node = alloc_flagged_object_node(NODE_SPRITE);
    if (node != NULL) {
        bet_effect = NODE_BODY(node);
        node->update_callback = update_wheel_betting_round;
    }

    node = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    /* BUG: Nothing here asks whether bet_effect was allocated. With the node pool exhausted, retail stores through
     * the null bet_effect here; the low 64 KB is mapped on the console, so the store does not fault. */
    bet_effect->center = node;
    if (node != NULL) {
        wheel = NODE_BODY(node);
        register_node(node, draw_linked_lit_meshes);
        position = node->position;
        mesh = (LitMeshSprite *)node->sprite;
        node->update_callback = update_casino_wheel;
        wheel->game = bet_effect;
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
        mesh->frame_entry = NULL;
        mesh->frame_index = 0;
        mesh->frame_ticks = 0;
        mesh->color.word = COLOR_NEUTRAL;
        position->x.v = WORLD_UNITS(864);
        position->y.v = WORLD_UNITS(864);
        position->z.v = 0;
        wheel->target = *position;
        wheel->interaction_script = interaction_script;
        init_scene_collider_face_no_carry(&wheel->scene, &wheel->target, casino_main_model_bounds);
    }

    for (index = WHEEL_FIELD_TWOFOLD; index >= WHEEL_FIELD_SIXFOLD; index--) {
        node = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        bet_effect->panels[index] = node;
        if (node != NULL) {
            register_node(node, draw_linked_lit_meshes);
            panel = NODE_BODY(node);
            position = node->position;
            node->update_callback = update_wheel_bet_field;
            panel->game = bet_effect;
            panel->index = index;
            mesh = (LitMeshSprite *)node->sprite;
            mesh->clut = 0;
            mesh->flags = 0;
            mesh->tpage_abr = 0;
            mesh->rotation[0] = 0;
            mesh->rotation[1] = 0;
            mesh->rotation[2] = 0;
            mesh->frame_entry = NULL;
            mesh->frame_index = 0;
            mesh->frame_ticks = 0;
            mesh->scale[0] = ONE;
            mesh->scale[1] = ONE;
            mesh->scale[2] = ONE;
            mesh->color.word = COLOR_NEUTRAL;
            mesh->mesh_index = casino_field_mesh_ids[panel->index];
            position->x.v = (index << 23) + 0x04600000;
            position->y.v = WORLD_UNITS(864);
            position->z.v = 0;
            panel->interaction_script = interaction_script;
            init_scene_collider_face_no_carry(&panel->scene, position, casino_field_bounds);
        }
    }

    rect.x = 112;
    rect.y = 449;
    rect.w = 48;
    rect.h = 1;
    StoreImage(&rect, casino_palette_row_backup);
    DrawSync(GPU_SYNC_WAIT);
    return 0;
}
