#include "common.h"
#include "town/scene/object/center_upload_data.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "shared/entity.h"
#include "town/scene/object.h"
#include "town/data.h"
#define AZ_FOREIGN_LOCAL_FUNC_800373DC
#define AZ_FOREIGN_LOCAL_FUNC_8023FA58
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_8023FA58
#undef AZ_FOREIGN_LOCAL_FUNC_800373DC

extern void *func_800373DC(); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */
extern void func_8023FA58(); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */

extern u8 D_8052643C[];

extern u8 D_805300C4[];

/* Creates and initializes a group of town objects and loads their graphics. */
void create_collection_center_group(void)
{
    RECT upload_rect;
    BettingGame *game;
    ObjectNodeHeader *object;
    LitMeshSprite *render_part;
    ObjectPosition *object_state;
    u8 *shared_state;
    s32 child_index;
    s32 unit_scale;

    game = 0;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: town/func_8080E59C). */
    do {
        upload_rect = collection_center_upload_rectangles[0];
    } while (0);
    object = func_800373DC(2, collection_center_upload_rectangles);
    shared_state = D_8052643C;
    if (object != 0) {
        game = NODE_BODY(object);
        object->update_callback = D_8052A0A4;
    }

    object = func_800373DC(0x136);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null game pointer
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    game->center = object;
    if (object != 0) {
        void *setup_target;
        ObjectPosition *saved_state;
        CollectionCenterControlBody *center;
        void *setup_table;
        s32 color;

        func_8003BC18(object, town_hud_object_template);
        color = 0x808080;
        center = NODE_BODY(object);
        setup_target = center->motion_work;
        saved_state = &center->saved_position;
        setup_table = D_805300DC;
        object_state = object->position;
        render_part = (LitMeshSprite *)object->sprite;
        object->update_callback = animate_collection_center_sprite;
        center->work = game;
        render_part->scale[0] = 0x1000;
        render_part->scale[1] = 0x1000;
        render_part->scale[2] = 0x1000;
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
        object_state->x.v = 0x03600000;
        object_state->y.v = 0x03600000;
        object_state->z.v = 0;
        *saved_state = *object_state;
        center->motion_data = shared_state;
        func_8023FA58(setup_target, saved_state, setup_table);
    }

    child_index = 2;
    unit_scale = 0x1000;
    do {
        object = func_800373DC(0x136);
        game->panels[child_index] = object;
        if (object != 0) {
            BettingPanel *panel;
            void *setup_target;
            void *setup_table;

            panel = NODE_BODY(object);
            setup_target = panel->motion_work;
            func_8003BC18(object, town_hud_object_template);
            object_state = object->position;
            render_part = (LitMeshSprite *)object->sprite;
            setup_table = D_805300C4;
            object->update_callback = D_8052AE20;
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
            render_part->color.word = 0x808080;
            render_part->mesh_index = *(s32 *)(D_805300C4 + 0x54 +
                (panel->index << 2));
            object_state->x.v = (child_index << 23) + 0x04600000;
            object_state->y.v = 0x03600000;
            object_state->z.v = 0;
            panel->motion_data = shared_state;
            func_8023FA58(setup_target, object_state, setup_table, render_part);
        }
        child_index--;
    } while (child_index >= 0);

    upload_rect.x = 0x70;
    upload_rect.y = 0x1C1;
    upload_rect.w = 0x30;
    upload_rect.h = 1;
    func_8006E8B8(&upload_rect, collection_center_image_data);
    func_8006E590(0);
}
