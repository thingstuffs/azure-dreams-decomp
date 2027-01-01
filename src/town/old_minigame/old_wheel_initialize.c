#include "common.h"
#include "town/scene/object/center_upload_data.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "shared/entity.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

/* Starts the older casino wheel: creates its controller, the wheel and three choice panels, and backs up a strip of
 * video memory. */
void old_wheel_initialize(void) {
    BettingGame *game = NULL;
    RECT backup_rect = { 112, 449, 48, 1 };
    ObjectNodeHeader *object;
    LitMeshSprite *render_part;
    ObjectPosition *position;
    const u8 *interaction_script;
    s32 child_index;
    s32 unit_scale;

    object = old_minigame_allocate_flagged_object_node(NODE_SPRITE);
    interaction_script = devkit_score_empty_interaction_script;
    if (object != NULL) {
        game = NODE_BODY(object);
        object->update_callback = old_wheel_update_controller;
    }

    object = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    /* BUG: Nothing here asks whether the game was allocated. With the node pool exhausted, retail stores through the
     * null game pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
    game->center = object;
    if (object != NULL) {
        SceneCollider *scene;
        ObjectPosition *collider_position;
        BettingWheel *center;
        void *bounds;
        s32 color;

        old_minigame_register_node(object, old_minigame_draw_linked_lit_meshes);
        color = COLOR_NEUTRAL;
        center = NODE_BODY(object);
        scene = &center->scene;
        collider_position = &center->target;
        bounds = old_wheel_center_bounds;
        position = object->position;
        render_part = (LitMeshSprite *)object->sprite;
        object->update_callback = old_wheel_update_spin;
        center->game = game;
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
        render_part->frame_entry = NULL;
        render_part->frame_index = 0;
        render_part->frame_ticks = 0;
        render_part->color.word = color;
        position->x.v = WORLD_UNITS(864);
        position->y.v = WORLD_UNITS(864);
        position->z.v = 0;
        *collider_position = *position;
        center->interaction_script = interaction_script;
        old_minigame_init_scene_collider(scene, collider_position, bounds);
    }

    child_index = WHEEL_FIELD_TWOFOLD;
    unit_scale = ONE;
    while (child_index >= WHEEL_FIELD_SIXFOLD) {
        object = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        game->panels[child_index] = object;
        if (object != NULL) {
            BettingPanel *panel;
            void *scene;
            CollisionBounds *bounds;

            panel = NODE_BODY(object);
            scene = &panel->scene;
            old_minigame_register_node(object, old_minigame_draw_linked_lit_meshes);
            position = object->position;
            render_part = (LitMeshSprite *)object->sprite;
            bounds = &betting_panel_trigger_bounds;
            object->update_callback = old_wheel_update_choice_panel;
            panel->game = game;
            panel->index = child_index;
            render_part->clut = 0;
            render_part->flags = 0;
            render_part->tpage_abr = 0;
            render_part->rotation[0] = 0;
            render_part->rotation[1] = 0;
            render_part->rotation[2] = 0;
            render_part->frame_entry = NULL;
            render_part->frame_index = 0;
            render_part->frame_ticks = 0;
            render_part->scale[0] = unit_scale;
            render_part->scale[1] = unit_scale;
            render_part->scale[2] = unit_scale;
            render_part->color.word = COLOR_NEUTRAL;
            render_part->mesh_index = old_wheel_panel_mesh_indices[panel->index + WHEEL_CHOICE_MESH_BASE];
            position->x.v = (child_index << 23) + 0x04600000;
            position->y.v = WORLD_UNITS(864);
            position->z.v = 0;
            panel->interaction_script = interaction_script;
            old_minigame_init_scene_collider(scene, position, bounds);
        }
        child_index--;
    }

    backup_rect.x = 112;
    backup_rect.y = 449;
    backup_rect.w = 48;
    backup_rect.h = 1;
    old_minigame_StoreImage(&backup_rect, old_wheel_palette_row_backup);
    old_minigame_DrawSync(0);
}
