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
#include "town/devkit/old_minigame_imports.h"





/* Starts the older tako game: its controller, the three targets with their sprites, and the score text. */
s32 old_tako_initialize(void)
{
    RootPair roots[2];
    TownScoreCounterBody *base;
    ObjectNodeHeader *obj;
    s32 label_y;
    RisingScorePanel *panel;
    TextGlyphBody *label;
    MenuLineBody *fade;
    u8 *copy_src;
    s32 i;
    s32 scale;
    s32 y;
    u8 value;

    base = 0;
    roots[0] = shop_display_label_text_pair;
    roots[1] = shop_display_counter_buffer_pair;
    old_tako_create_timed_sound(0x5A);
    func_800351A8(0x3B, 0);

    obj = allocate_flagged_object_node_800373DC(NODE_SPRITE);
    copy_src = shop_display_counter_text_template;
    i = 2;
    if (obj != 0) {
        base = NODE_BODY(obj);
        obj->update_callback = old_tako_update_controller;
        base->area = rand_80071494() & 1;
    }

    scale = ONE;
    do {
        obj = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null counter pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        base->panels[i] = (RisingScorePanelNode *)obj;
        if (obj != 0) {
            SpriteFrameState *part;
            ObjectPosition *position;

            obj->update_callback = old_tako_update_target;
            register_node_8003BC18(obj, project_sprite_chain_8003C558);
            part = obj->sprite;
            position = obj->position;
            panel = NODE_BODY(obj);
            position->x.v = WORLD_UNITS(0x560);
            position->y.v = (i << 22) + 0x03E00000;
            position->z.v = WORLD_UNITS(128);
            position->velocity_z.v = WORLD_UNITS(-4);
            panel->score = base;
            panel->column = i;
            part->scale_y = scale;
            part->scale_x = scale;
            select_record_entry_and_value_80034A1C(part, shop_panel_sprite_entries, 0);
            part->color.word = COLOR_NEUTRAL;
            panel->interaction_script = devkit_shop_panel_empty_interaction_script;
            func_8023FA58(panel->work, obj->position, shop_display_panel_collision_bounds);
        }
        i--;
    } while (i >= 0);

    i = 1;
    y = 0x2C;
    while (i >= 0) {
        obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = old_tako_retire_label_on_exit;
            register_node_8003BC18(obj, build_text_glyph_sprites_8005860C);
            label->x = 0x20;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, 498);
            label->y = y;
            label->color = COLOR_NEUTRAL;
            label->text = roots[0].entries[i];
            label->owner = base;
        }
        i--;
        y -= 0xC;
    }

    i = 1;

    while (i >= 0) {
        char *dst_first;
        char *dst_second;

        value = copy_src[i];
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
            obj->update_callback = old_tako_update_value_text;
            register_node_8003BC18(obj, build_text_glyph_sprites_8005860C);
            label->x = 0x50;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, 498);
            label->y = label_y;
            label->color = COLOR_NEUTRAL;
            label->text = roots[1].entries[i];
            switch (i) {
            case 0:
                label->value = &base->completed;
                break;
            case 1:
                label->value = &base->score;
                break;
            }
            label->owner = base;
        }
        i--;
        label_y -= 0xC;
    }

    obj = allocate_list_node_800374FC(1, &scene_object_factory_data);
    if (obj != 0) {
        s32 final_dim;
        u32 final_color;

        fade = NODE_BODY(obj);
        obj->update_callback = old_tako_fade_tile_on_exit;
        register_node_8003BC18(obj, build_menu_line_tile_packets_8005888C);
        final_color = 0x00404040;
        final_dim = 0x1C;
        fade->panel.x = final_dim;
        fade->panel.y = final_dim;
        fade->panel.width = 0x48;
        fade->panel.height = final_dim;
        fade->panel.blend_mode = BLEND_RATE_SUBTRACT;
        fade->panel.color = final_color;
        fade->owner = base;
        fade->panel.flags |= MENU_LINE_SEMI_TRANS;
    }
    return 0;
}
/* The two RootPair copies account for four pointers on the stack. The body
 * stores the number pointer in each switch arm before storing the controller. */
