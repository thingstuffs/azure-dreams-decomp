#include "town/minigame/image_labels.h"
#include "engine/graphics.h"
#include "town/minigame/tako.h"
#include "common.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/map.h"
#include "town/minigame.h"
#include "town/scene.h"
#include "town/minigame/position.h"
#include "town/minigame/state.h"
#include "town/minigame/tako_child_body.h"
#include "main/data.h"

/* Creates a parent object, three children, paired display rows, and a final display element. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_tako_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    TakoMinigameState *parent_state = NULL;
    void * left_data[2] = { tako_shot_count_label, tako_score_label };
    u8 *right_data[2] = { tako_shot_count_text_buffer, tako_score_text_buffer };
    ObjectNodeHeader *object;
    TakoChildBody *child_state;
    TextGlyphBody *left_state;
    TextGlyphBody *right_state;
    MenuLineBody *final_state;
    SpriteFrameState *draw_state;
    ObjectPosition *packet;
    u8 *initial_data = tako_counter_text_template;
    s32 index;
    s32 final_extent;

    tw_sd_sq_ld_call(0x24, 0x200);
    create_timed_sound(0x5A);
    set_packed_2bit_flag(0x3C, 0);

    object = allocate_flagged_object_node(NODE_SPRITE);
    if (object != NULL) {
        parent_state = NODE_BODY(object);
        object->update_callback = update_tako_minigame;
        parent_state->timing_pattern = rand() & 1;
    }

    for (index = 2; index >= 0; index--) {
        object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent_state->targets[index] = (struct TakoChildNode *)object;
        if (object != NULL) {
            object->update_callback = update_tako_target;
            register_node(object, project_sprite_chain);
            child_state = NODE_BODY(object);
            draw_state = object->sprite;
            packet = object->position;
            packet->x.v = WORLD_UNITS(0x560);
            packet->y.v = (index << 0x16) + 0x03E00000;
            packet->z.v = WORLD_UNITS(128);
            packet->velocity_z.v = WORLD_UNITS(-4);
            child_state->parent = parent_state;
            child_state->throw_index = index;
            draw_state->scale_x = draw_state->scale_y = ONE;
            select_record_entry_and_value(draw_state, tako_minigame_sprites, 0);
            draw_state->color.word = COLOR_NEUTRAL;
            child_state->interaction_script = tako_empty_interaction_script;
            init_scene_node_mode_1(&child_state->scene, object->position, tako_target_collision_bounds);
        }
    }

    for (index = 1; index >= 0; index--) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        left_state = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = retire_scene_label_after_exit_flag;
            register_node(object, build_text_glyph_sprites);
            left_state->x = 0x20;
            left_state->blend_mode = BLEND_RATE_ADD_QUARTER;
            left_state->clut = CLUT_ID(0, 498);
            left_state->y = index * 0xC + 0x20;
            left_state->color = COLOR_NEUTRAL;
            left_state->text = left_data[index];
            left_state->owner = parent_state;
        }
    }

    for (index = 1; index >= 0; index--) {
        right_data[0][index] = right_data[1][index] = initial_data[index];
    }

    for (index = 1; index >= 0; index--) {
        object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
        right_state = NODE_BODY(object);
        if (object != NULL) {
            object->update_callback = update_value_text_entry;
            register_node(object, build_text_glyph_sprites);
            right_state->x = 0x50;
            right_state->blend_mode = BLEND_RATE_ADD_QUARTER;
            right_state->clut = CLUT_ID(0, 498);
            right_state->y = index * 0xC + 0x20;
            right_state->color = COLOR_NEUTRAL;
            right_state->text = right_data[index];
            switch (index) {
            case 0:
                right_state->number = &parent_state->shots_launched;
                break;
            case 1:
                right_state->number = &parent_state->score;
                break;
            }
            right_state->owner = parent_state;
        }
    }

    object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = fade_scene_tile_after_linked_flag;
        register_node(object, build_menu_line_tile_packets);
        final_state = NODE_BODY(object);
        final_extent = 0x1C;
        final_state->panel.x = final_extent;
        final_state->panel.y = final_extent;
        final_state->panel.width = 0x48;
        final_state->panel.height = final_extent;
        final_state->panel.blend_mode = BLEND_RATE_SUBTRACT;
        final_state->panel.flags |= MENU_LINE_SEMI_TRANS;
        final_state->panel.color = 0x00404040;
        final_state->owner = parent_state;
    }

    return 0;
}

