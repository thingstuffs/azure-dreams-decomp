#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/effect.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/object/menu_visual_data.h"
#define AZ_FOREIGN_LOCAL_SELECT_RECORD_ENTRY_AND_VALUE_80034A1C
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_SELECT_RECORD_ENTRY_AND_VALUE_80034A1C


extern s32 select_record_entry_and_value_80034A1C(); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */



/* Build the shop display: the root object plus three item panels and their sprites. */
s32 create_shop_display(void)
{
    u8 *copy_ptr;
    RootPair roots[2];
    TownScoreCounterBody *base;
    ObjectNodeHeader *obj;
    RisingScorePanelNode **slot;
    s32 label_y;
    RisingScorePanel *panel;
    RisingScoreTextDisplay *label;
    RisingScoreFade *fade;
    u8 *copy_src;
    s32 i;
    s32 scale;
    s32 y;
    u8 value;

    base = 0;
    roots[0] = shop_display_label_text_pair;
    roots[1] = shop_display_counter_buffer_pair;
    create_value_object(0x5A);
    func_800351A8(0x3B, 0);

    obj = allocate_flagged_object_node_800373DC(2);
    copy_src = shop_display_counter_text_template;
    i = 2;
    if (obj != 0) {
        base = NODE_BODY(obj);
        obj->update_callback = run_scheduled_three_actor_display;
        base->area = rand_80071494() & 1;
    }

    scale = ONE;
    slot = &base->panels[2];
    do {
        obj = allocate_flagged_object_node_800373DC(0x136);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null counter pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        *slot = (RisingScorePanelNode *)obj;
        if (obj != 0) {
            SpriteFrameState *part;
            ObjectPosition *position;

            obj->update_callback = advance_shop_item_panel;
            register_node_8003BC18(obj, score_sprite_draw_callback_address);
            part = obj->sprite;
            position = obj->position;
            panel = NODE_BODY(obj);
            position->x.v = 0x05600000;
            position->y.v = (i << 22) + 0x03E00000;
            position->z.v = 0x00800000;
            position->velocity_z.v = -0x40000;
            panel->score = base;
            panel->column = i;
            part->scale_y = scale;
            part->scale_x = scale;
            select_record_entry_and_value_80034A1C(part, shop_panel_sprite_entries, 0, position);
            part->color.word = COLOR_NEUTRAL;
            panel->interaction_script = devkit_shop_panel_empty_interaction_script;
            func_8023FA58(panel->work, obj->position, shop_display_panel_collision_bounds);
        }
        i--;
        slot--;
    } while (i >= 0);

    i = 1;
    y = 0x2C;
    while (i >= 0) {
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = set_record_flags_when_linked;
            register_node_8003BC18(obj, menu_entry_draw_callback_address);
            label->x = 0x20;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->y = y;
            label->color = 0x00808080;
            label->text = roots[0].entries[i];
            label->controller = base;
        }
        i--;
        y -= 0xC;
    }

    i = 1;

    copy_ptr = copy_src + 1;
    while (i >= 0) {
        char *dst_first;
        char *dst_second;

        value = *copy_ptr;
        copy_ptr--;
        dst_first = roots[1].entries[0];
        dst_second = roots[1].entries[1];
        dst_first += i;
        dst_second += i;
        i--;
        *dst_second = value;
        *dst_first = value;
    }

    i = 1;
    label_y = 0x2C;
    while (i >= 0) {
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = update_number_display_record;
            register_node_8003BC18(obj, menu_entry_draw_callback_address);
            label->x = 0x50;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->y = label_y;
            label->color = 0x00808080;
            label->text = roots[1].entries[i];
            switch (i) {
            case 0:
                label->value = &base->completed;
                break;
            case 1:
                label->value = &base->score;
                break;
            }
            label->controller = base;
        }
        i--;
        label_y -= 0xC;
    }

    obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
    if (obj != 0) {
        s32 final_dim;
        u32 final_color;

        fade = NODE_BODY(obj);
        obj->update_callback = fade_effect_color_until_done;
        register_node_8003BC18(obj, menu_cursor_object_template);
        final_color = 0x00404040;
        final_dim = 0x1C;
        fade->x = final_dim;
        fade->y = final_dim;
        fade->width = 0x48;
        fade->height = final_dim;
        fade->tpage_mode = 2;
        fade->color = final_color;
        fade->controller = base;
        fade->flags |= 1;
    }
    return 0;
}
/* The two RootPair copies account for four pointers on the stack. The body
 * stores the number pointer in each switch arm before storing the controller. */
