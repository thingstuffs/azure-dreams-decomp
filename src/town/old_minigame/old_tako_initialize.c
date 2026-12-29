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
#include "town/scene/motion.h"

enum { TAKO_TEXT_LABELS = 0 };





/* Starts the older tako game: its controller, the three targets with their sprites, and the score text. */
s32 old_tako_initialize(void)
{
    RootPair roots[2];
    TakoMinigameState *controller;
    ObjectNodeHeader *obj;
    s32 label_y;
    TakoChildBody *target;
    TextGlyphBody *label;
    MenuLineBody *fade;
    u8 *copy_src;
    s32 i;
    s32 scale;
    s32 y;
    u8 text_char;

    controller = 0;
    roots[TAKO_TEXT_LABELS] = old_tako_score_labels;
    roots[1] = old_tako_counter_buffers;
    old_tako_create_timed_sound(0x5A);
    func_800351A8(0x3B, 0);

    obj = allocate_flagged_object_node_800373DC(NODE_SPRITE);
    copy_src = old_tako_counter_text_template;
    i = 2;
    if (obj != 0) {
        controller = NODE_BODY(obj);
        obj->update_callback = old_tako_update_controller;
        controller->timing_pattern = rand_80071494() & 1;
    }

    scale = ONE;
    do {
        obj = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        /* BUG: Nothing here asks whether the counter was allocated. With the node pool exhausted, retail stores
         * through the null counter pointer here; the low 64 KB is mapped on the console, so the store does not
         * fault. */
        controller->targets[i] = (TakoChildNode *)obj;
        if (obj != 0) {
            SpriteFrameState *target_sprite;
            ObjectPosition *position;

            obj->update_callback = old_tako_update_target;
            register_node_8003BC18(obj, project_sprite_chain_8003C558);
            target_sprite = obj->sprite;
            position = obj->position;
            target = NODE_BODY(obj);
            position->x.v = WORLD_UNITS(0x560);
            position->y.v = (i << 22) + 0x03E00000;
            position->z.v = WORLD_UNITS(128);
            position->velocity_z.v = WORLD_UNITS(-4);
            target->parent = controller;
            target->throw_index = i;
            target_sprite->scale_y = scale;
            target_sprite->scale_x = scale;
            select_record_entry_and_value_80034A1C(target_sprite, old_tako_idle_sprite_entries, 0);
            target_sprite->color.word = COLOR_NEUTRAL;
            target->interaction_script = old_tako_empty_interaction_script;
            func_8023FA58(&target->scene, obj->position, old_tako_target_bounds);
        }
        i--;
    } while (i >= 0);

    i = 1;
    y = 0x2C;
    while (i >= 0) {
        obj = allocate_list_node_800374FC(1, &old_minigame_node_list);
        if (obj != 0) {
            label = NODE_BODY(obj);
            obj->update_callback = old_tako_retire_label_on_exit;
            register_node_8003BC18(obj, build_text_glyph_sprites_8005860C);
            label->x = 0x20;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, 498);
            label->y = y;
            label->color = COLOR_NEUTRAL;
            label->text = roots[TAKO_TEXT_LABELS].entries[i];
            label->owner = controller;
        }
        i--;
        y -= 0xC;
    }

    i = 1;

    while (i >= 0) {
        char *dst_first;
        char *dst_second;

        text_char = copy_src[i];
        dst_first = roots[1].entries[0];
        dst_second = roots[1].entries[1];
        dst_first += i;
        dst_second += i;
        i--;
        *dst_second = text_char;
        *dst_first = text_char;
    }

    i = 1;
    label_y = 0x2C;
    while (i >= 0) {
        obj = allocate_list_node_800374FC(1, &old_minigame_node_list);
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
                label->number = &controller->shots_launched;
                break;
            case 1:
                label->number = &controller->score;
                break;
            }
            label->owner = controller;
        }
        i--;
        label_y -= 0xC;
    }

    obj = allocate_list_node_800374FC(1, &old_minigame_node_list);
    if (obj != 0) {
        s32 margin_or_height;
        u32 initial_color;

        fade = NODE_BODY(obj);
        obj->update_callback = old_tako_fade_tile_on_exit;
        register_node_8003BC18(obj, build_menu_line_tile_packets_8005888C);
        initial_color = 0x00404040;
        margin_or_height = 0x1C;
        fade->panel.x = margin_or_height;
        fade->panel.y = margin_or_height;
        fade->panel.width = 0x48;
        fade->panel.height = margin_or_height;
        fade->panel.blend_mode = BLEND_RATE_SUBTRACT;
        fade->panel.color = initial_color;
        fade->owner = controller;
        fade->panel.flags |= MENU_LINE_SEMI_TRANS;
    }
    return 0;
}
/* The two RootPair copies account for four pointers on the stack. The body
 * stores the number pointer in each switch arm before storing the controller. */
