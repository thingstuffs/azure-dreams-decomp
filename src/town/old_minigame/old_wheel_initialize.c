#include "common.h"
#include "town/scene/object/center_upload_data.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "shared/entity.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"


/* Starts the older casino wheel: loads its pictures, creates the wheel, its controller and the choice panels. */
void old_wheel_initialize(void)
{
    BettingGame *game = 0;
    RECT upload_rect = { 112, 449, 48, 1 };
    ObjectNodeHeader *object;
    LitMeshSprite *render_part;
    ObjectPosition *object_state;
    const u8 *interaction_script;
    s32 child_index;
    s32 unit_scale;

    object = allocate_flagged_object_node_800373DC(NODE_SPRITE);
    interaction_script = devkit_score_empty_interaction_script;
    if (object != 0) {
        game = NODE_BODY(object);
        object->update_callback = old_wheel_update_controller;
    }

    object = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null game pointer
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    game->center = object;
    if (object != 0) {
        void *setup_target;
        ObjectPosition *saved_state;
        CollectionCenterControlBody *center;
        void *setup_table;
        s32 color;

        register_node_8003BC18(object, draw_linked_lit_meshes_8003D588);
        color = COLOR_NEUTRAL;
        center = NODE_BODY(object);
        setup_target = center->motion_work;
        saved_state = &center->saved_position;
        setup_table = collection_center_collision_bounds;
        object_state = object->position;
        render_part = (LitMeshSprite *)object->sprite;
        object->update_callback = old_wheel_update_spin;
        center->work = game;
        render_part->scale[0] = ONE;
        render_part->scale[1] = ONE;
        render_part->scale[2] = ONE;
        render_part->depth_bias = 3;
        render_part->mesh_index = 0x2D;
        render_part->clut = 0;
        render_part->flags = 0;
        render_part->tpage_abr = 0;
        render_part->rotation[0] = 0;
        render_part->rotation[1] = 0;
        render_part->rotation[2] = 0;
        render_part->frame_entry = 0;
        render_part->frame_index = 0;
        render_part->frame_ticks = 0;
        render_part->color.word = color;
        object_state->x.v = WORLD_UNITS(0x360);
        object_state->y.v = WORLD_UNITS(0x360);
        object_state->z.v = 0;
        *saved_state = *object_state;
        center->interaction_script = interaction_script;
        func_8023FA58(setup_target, saved_state, setup_table);
    }

    child_index = 2;
    unit_scale = ONE;
    while (child_index >= 0) {
        object = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        game->panels[child_index] = object;
        if (object != 0) {
            BettingPanel *panel;
            void *setup_target;
            void *setup_table;

            panel = NODE_BODY(object);
            setup_target = panel->motion_work;
            register_node_8003BC18(object, draw_linked_lit_meshes_8003D588);
            object_state = object->position;
            render_part = (LitMeshSprite *)object->sprite;
            setup_table = betting_panel_trigger_bounds;
            object->update_callback = old_wheel_update_choice_panel;
            panel->game = game;
            panel->index = child_index;
            render_part->clut = 0;
            render_part->flags = 0;
            render_part->tpage_abr = 0;
            render_part->rotation[0] = 0;
            render_part->rotation[1] = 0;
            render_part->rotation[2] = 0;
            render_part->frame_entry = 0;
            render_part->frame_index = 0;
            render_part->frame_ticks = 0;
            render_part->scale[0] = unit_scale;
            render_part->scale[1] = unit_scale;
            render_part->scale[2] = unit_scale;
            render_part->color.word = COLOR_NEUTRAL;
            render_part->mesh_index = item_panel_state_sprite_sources[panel->index + 6];
            object_state->x.v = (child_index << 23) + 0x04600000;
            object_state->y.v = WORLD_UNITS(0x360);
            object_state->z.v = 0;
            panel->interaction_script = interaction_script;
            func_8023FA58(setup_target, object_state, setup_table);
        }
        child_index--;
    }

    upload_rect.x = 0x70;
    upload_rect.y = 0x1C1;
    upload_rect.w = 0x30;
    upload_rect.h = 1;
    StoreImage_8006E8B8(&upload_rect, collection_center_image_data);
    func_8006E590(0);
}
