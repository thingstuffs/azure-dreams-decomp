#include "engine/util.h"
#include "slus.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

u32 strlen();


enum DisplayTurnStage {
    DISPLAY_TURN_FIRST_QUARTER = 0,
    DISPLAY_TURN_SECOND_QUARTER = 1,
    DISPLAY_TURN_THIRD_QUARTER = 2,
};

/* Updates a display transition, synchronizes rotation and shading, and refreshes its counters. */
void update_display_transition(DungeonMenuSetupBody *transition, MenuDisplayNode *node) {
    s32 phase_offset;
    s32 flag_or_delay;
    s32 frames_left;
    s32 stage;
    s16 *angle;
    s16 *angle_step;
    s16 *paired_angle;
    u8 first_counter;
    u8 second_counter;
    u8 shade;
    u8 paired_shade;
    u8 neutral_shade;
    MenuDisplayBlock *shade_source;
    MenuDisplayBlock *red_channel;
    MenuDisplayBlock *green_channel;
    MenuDisplayBlock *blue_channel;
    MenuDisplayBlock *layout;
    MenuDisplayBlock *color_reset;
    MenuDisplayBlock *paired_color_reset;
    MenuDisplayBlock *paired_color;

    if (transition->turn_frames != 0) {
        stage = transition->turn_stage;
        switch (stage) {
        case DISPLAY_TURN_FIRST_QUARTER:
            if ((((u16)node->vector->position.rotation_x >> 0xA) & 3) == 1) {
                SD_Call(0x504);
                flag_or_delay = transition->label_pending;
                stage = transition->turn_stage;
                flag_or_delay ^= 1;
                transition->label_pending = flag_or_delay;
                flag_or_delay = transition->label_shown;
                stage += 1;
                transition->turn_stage = stage;
                flag_or_delay ^= 1;
                transition->label_shown = flag_or_delay;
            }
        /* fallthrough */
        case DISPLAY_TURN_SECOND_QUARTER:
            if ((((u16)node->vector->position.rotation_x >> 0xA) & 3) == 2) {
                transition->turn_delay = 0x10;
                transition->turn_stage = (s32) (transition->turn_stage + 1);
            }
            break;
        case DISPLAY_TURN_THIRD_QUARTER:
            if ((((u16)node->vector->position.rotation_x >> 0xA) & 3) == 3) {
                SD_Call(0x504);
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                transition->label_shown = (s32) (transition->label_shown ^ 1);
                transition->label_pending = (s32) (transition->label_pending ^ 1);
            }
            break;
        }
        if (transition->label_pending != 0) {
            if (transition->label_shown != 0) {
                flag_optional_object_for_removal(transition->tables.nodes[8].draw_commands);
                copy_cached_hud_rectangle_to_fixed_position();
                layout = transition->tables.blocks;
                layout[8].fields.x = (s16) (((3 - (strlen(transition->label_text) >> 1)) * 6) + 0xA4);
                transition->tables.nodes[8].draw_commands = create_label_glyph_entries(transition->label_text, 6);
                if (transition->tables.nodes[8].draw_commands == 0) {
                    return;
                }
                transition->label_pending = 0;
            } else {
                flag_optional_object_for_removal(transition->tables.nodes[8].draw_commands);
                transition->tables.nodes[8].draw_commands = 0;
                transition->cached_hp = 0;
                transition->cached_max_hp = 0;
                copy_menu_vram_block();
                transition->label_pending = 0;
            }
        }
        red_channel = node->block;
        green_channel = red_channel;
        blue_channel = red_channel;
        angle = &node->vector->position.rotation_x;
        phase_offset = 0x400 - ((*angle - 0x400) & 0x7FF);
        if ((*angle & 0x7FF) < 0x400) {
            shade = (phase_offset >> 4) - 0x80;
        } else {
            shade = (phase_offset >> 3) - 0x80;
        }
        blue_channel->color.b = shade;
        green_channel->color.g = shade;
        red_channel->color.r = shade;
        shade_source = node->block;
        paired_color = transition->tables.nodes[8].block;
        paired_shade = shade_source->color.r;
        paired_color->color.b = paired_shade;
        paired_color->color.g = paired_shade;
        paired_color->color.r = paired_shade;
        flag_or_delay = transition->turn_delay;
        if (flag_or_delay == 0) {
            angle_step = &node->vector->position.rotation_x;
            *angle_step += 0x80;
            paired_angle = &transition->tables.nodes[8].vector->position.rotation_x;
            *paired_angle += 0x80;
            frames_left = transition->turn_frames - 1;
            transition->turn_frames = frames_left;
            if (frames_left == 0) {
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                node->vector->position.rotation_x = 0;
                transition->tables.nodes[8].vector->position.rotation_x = 0x800;
                neutral_shade = 0x80U;
                color_reset = node->block;
                color_reset->color.b = neutral_shade;
                color_reset->color.g = neutral_shade;
                color_reset->color.r = neutral_shade;
                paired_color_reset = transition->tables.nodes[8].block;
                paired_color_reset->color.b = neutral_shade;
                paired_color_reset->color.g = neutral_shade;
                paired_color_reset->color.r = neutral_shade;
            }
        } else {
            transition->turn_delay = (s32) (flag_or_delay - 1);
        }
    }
    if (transition->label_shown == 0) {
        first_counter = primary_actor_record->hp;
        if (first_counter != transition->cached_hp) {
            draw_hud_number_tall(first_counter, transition->cached_hp, 3, 0x1CA, 0x19C, 1);
        }
        second_counter = primary_actor_record->max_hp;
        if (second_counter != transition->cached_max_hp) {
            draw_hud_number_short(second_counter, transition->cached_max_hp, 3, 0x1DA, 0x1A4, 1);
        }
    }
}
