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
#include "engine/text.h"
#include "engine/util.h"

#define TAKO_TEXT_LABELS 0

/* Starts the older tako game: its controller, the three targets with their sprites, and the score text. */
s32 old_tako_initialize(void) {
    RootPair score_text_sets[2];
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

    controller = NULL;
    score_text_sets[TAKO_TEXT_LABELS] = old_tako_score_labels;
    score_text_sets[1] = old_tako_counter_buffers;
    old_tako_create_timed_sound(90);
    old_minigame_set_packed_2bit_flag(0x3B, CATALOG_MARK_AVAILABLE);

    obj = old_minigame_allocate_flagged_object_node(NODE_SPRITE);
    copy_src = old_tako_counter_text_template;
    i = 2;
    if (obj != NULL) {
        controller = NODE_BODY(obj);
        obj->update_callback = old_tako_update_controller;
        controller->timing_pattern = old_minigame_rand() & TAKO_SCHEDULE_MASK;
    }

    scale = ONE;
    do {
        obj = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        /* BUG: Nothing here asks whether the counter was allocated. With the node pool exhausted, retail stores
         * through the null counter pointer here; the low 64 KB is mapped on the console, so the store does not
         * fault. */
        controller->targets[i] = (TakoChildNode *)obj;
        if (obj != NULL) {
            SpriteFrameState *target_sprite;
            ObjectPosition *position;

            obj->update_callback = old_tako_update_target;
            old_minigame_register_node(obj, old_minigame_project_sprite_chain);
            target_sprite = obj->sprite;
            position = obj->position;
            target = NODE_BODY(obj);
            position->x.v = WORLD_UNITS(1376);
            position->y.v = (i << 22) + 0x03E00000;
            position->z.v = WORLD_UNITS(128);
            position->velocity_z.v = WORLD_UNITS(-4);
            target->parent = controller;
            target->throw_index = i;
            target_sprite->scale_y = scale;
            target_sprite->scale_x = scale;
            old_minigame_select_record_entry_and_value(target_sprite, old_tako_idle_sprite_entries, 0);
            target_sprite->color.word = COLOR_NEUTRAL;
            target->interaction_script = old_tako_empty_interaction_script;
            func_8023FA58(&target->scene, obj->position, old_tako_target_bounds);
        }
        i--;
    } while (i >= 0);

    i = TAKO_ROW_SCORE;
    y = 44;
    while (i >= 0) {
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            label = NODE_BODY(obj);
            obj->update_callback = old_tako_retire_label_on_exit;
            old_minigame_register_node(obj, old_minigame_build_text_glyph_sprites);
            label->x = 32;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->y = y;
            label->color = COLOR_NEUTRAL;
            label->text = score_text_sets[TAKO_TEXT_LABELS].row_text[i];
            label->owner = controller;
        }
        i--;
        y -= 12;
    }

    i = 1;

    while (i >= 0) {
        char *dst_first;
        char *dst_second;

        text_char = copy_src[i];
        dst_first = score_text_sets[1].row_text[TAKO_ROW_SHOTS];
        dst_second = score_text_sets[1].row_text[TAKO_ROW_SCORE];
        dst_first += i;
        dst_second += i;
        i--;
        *dst_second = text_char;
        *dst_first = text_char;
    }

    i = TAKO_ROW_SCORE;
    label_y = 44;
    while (i >= 0) {
        obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
        if (obj != NULL) {
            label = NODE_BODY(obj);
            obj->update_callback = old_tako_update_value_text;
            old_minigame_register_node(obj, old_minigame_build_text_glyph_sprites);
            label->x = 80;
            label->blend_mode = BLEND_RATE_ADD_QUARTER;
            label->clut = CLUT_ID(0, GLYPH_CLUT_ROW);
            label->y = label_y;
            label->color = COLOR_NEUTRAL;
            label->text = score_text_sets[1].row_text[i];
            switch (i) {
            case TAKO_ROW_SHOTS:
                label->number = &controller->shots_launched;
                break;
            case TAKO_ROW_SCORE:
                label->number = &controller->score;
                break;
            }
            label->owner = controller;
        }
        i--;
        label_y -= 12;
    }

    obj = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
    if (obj != NULL) {
        s32 margin_or_height;
        u32 initial_color;

        fade = NODE_BODY(obj);
        obj->update_callback = old_tako_fade_tile_on_exit;
        old_minigame_register_node(obj, old_minigame_build_menu_line_tile_packets);
        initial_color = MINIGAME_PANEL_GRAY;
        margin_or_height = 0x1C;
        fade->panel.x = margin_or_height;
        fade->panel.y = margin_or_height;
        fade->panel.width = 72;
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
