#include "engine/util.h"
#include "slus.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "dungeon/menu/object_table_initialization_g00375.h"
#include "shared/direction.h"



enum DisplayTurnStage {
    DISPLAY_TURN_FIRST_QUARTER = 0,
    DISPLAY_TURN_SECOND_QUARTER = 1,
    DISPLAY_TURN_THIRD_QUARTER = 2,
};

/* Updates a display transition, synchronizes rotation and shading, and refreshes its counters. */
void update_hud_turn_label_and_hp(DungeonMenuSetupBody *transition, MenuDisplayNode *node) {
    s32 phase_offset;
    s32 flag_or_delay;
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
    u32 label_length;
    MenuDisplayBlock *color_reset;
    MenuDisplayBlock *paired_color_reset;
    MenuDisplayBlock *paired_color;

    if (transition->turn_frames != 0) {
        stage = transition->turn_stage;
        switch (stage) {
        case DISPLAY_TURN_FIRST_QUARTER:
            if (((node->vector->position.rotation_x >> 0xA) & 3) == 1) {
                SD_Call(AUDIO_PANEL_TURN);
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
            if (((node->vector->position.rotation_x >> 0xA) & 3) == 2) {
                transition->turn_delay = 0x10;
                transition->turn_stage++;
            }
            break;
        case DISPLAY_TURN_THIRD_QUARTER:
            if (((node->vector->position.rotation_x >> 0xA) & 3) == 3) {
                SD_Call(AUDIO_PANEL_TURN);
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                transition->label_shown ^= 1;
                transition->label_pending ^= 1;
            }
            break;
        }
        if (transition->label_pending != 0) {
            if (transition->label_shown != 0) {
                flag_optional_object_for_removal(transition->tables.nodes[8].draw_commands);
                copy_cached_hud_rectangle_to_fixed_position();
                layout = transition->tables.blocks;
                label_length = strlen(transition->label_text);
                layout[8].fields.x = ((3 - (label_length / 2)) * 6) + 0xA4;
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
        phase_offset = ANGLE_QUARTER_TURN - ((*angle - ANGLE_QUARTER_TURN) & 0x7FF);
        if ((*angle & 0x7FF) < ANGLE_QUARTER_TURN) {
            shade = (phase_offset >> 4) - 0x80;
        } else {
            shade = (phase_offset >> 3) - 0x80;
        }
        red_channel->color.c.r = green_channel->color.c.g = blue_channel->color.c.b = shade;
        shade_source = node->block;
        paired_color = transition->tables.nodes[8].block;
        paired_shade = shade_source->color.c.r;
        paired_color->color.c.r = paired_color->color.c.g = paired_color->color.c.b = paired_shade;
        flag_or_delay = transition->turn_delay;
        if (flag_or_delay == 0) {
            angle_step = &node->vector->position.rotation_x;
            *angle_step += 0x80;
            paired_angle = &transition->tables.nodes[8].vector->position.rotation_x;
            *paired_angle += 0x80;
            transition->turn_frames--;
            if (transition->turn_frames == 0) {
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                node->vector->position.rotation_x = 0;
                transition->tables.nodes[8].vector->position.rotation_x = ANGLE_HALF_TURN;
                neutral_shade = COLOR_NEUTRAL_LEVEL;
                color_reset = node->block;
                color_reset->color.c.r = color_reset->color.c.g = color_reset->color.c.b = neutral_shade;
                paired_color_reset = transition->tables.nodes[8].block;
                paired_color_reset->color.c.r = paired_color_reset->color.c.g =
                    paired_color_reset->color.c.b = neutral_shade;
            }
        } else {
            transition->turn_delay = flag_or_delay - 1;
        }
    }
    if (transition->label_shown == 0) {
        first_counter = primary_actor_record->creature.hp;
        if (first_counter != transition->cached_hp) {
            draw_hud_number_tall(first_counter, transition->cached_hp, 3, 0x1CA, 0x19C, 1);
        }
        second_counter = primary_actor_record->creature.max_hp;
        if (second_counter != transition->cached_max_hp) {
            draw_hud_number_short(second_counter, transition->cached_max_hp, 3, 0x1DA, 0x1A4, 1);
        }
    }
}
