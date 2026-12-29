#include "engine/util.h"
#include "slus.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "dungeon/menu/object_table_initialization_g00375.h"
#include "shared/direction.h"

enum { ANGLE_QUADRANT_MASK = 3 };
enum { HUD_TURN_LABEL_STYLE = 6 };



enum DisplayTurnStage {
    DISPLAY_TURN_FIRST_QUARTER = 0,
    DISPLAY_TURN_SECOND_QUARTER = 1,
    DISPLAY_TURN_THIRD_QUARTER = 2,
};

/* Index of the turning label in the parallel HUD node and block tables. */
enum HudTurnNode {
    HUD_TURN_LABEL_NODE = 8, /* Center the temporary label and turn it with the HP display */
};

/* Turns the HP panel over to show a label, holds it for 16 ticks and turns it back. While the HP side shows, redraws
 * the numbers that have changed. */
void update_hud_turn_label_and_hp(DungeonMenuSetupBody *transition, MenuDisplayNode *node) {
    s32 phase_offset;
    s32 flag_or_delay;
    s32 stage;
    s16 *angle;
    s16 *rotation_x;
    s16 *paired_angle;
    u8 hp;
    u8 max_hp;
    u8 shade;
    u8 paired_shade;
    u8 neutral_shade;
    MenuDisplayBlock *shade_source;
    MenuDisplayBlock *block_for_r;
    MenuDisplayBlock *block_for_g;
    MenuDisplayBlock *block_for_b;
    MenuDisplayBlock *layout;
    u32 label_length;
    MenuDisplayBlock *color_reset;
    MenuDisplayBlock *paired_color_reset;
    MenuDisplayBlock *paired_color;

    if (transition->turn_frames != 0) {
        stage = transition->turn_stage;
        switch (stage) {
        case DISPLAY_TURN_FIRST_QUARTER:
            if (((node->vector->position.rotation_x >> ANGLE_QUADRANT_SHIFT) & ANGLE_QUADRANT_MASK) == 1) {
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
            if (((node->vector->position.rotation_x >> ANGLE_QUADRANT_SHIFT) & ANGLE_QUADRANT_MASK) == 2) {
                transition->turn_delay = 0x10;
                transition->turn_stage++;
            }
            break;
        case DISPLAY_TURN_THIRD_QUARTER:
            if (((node->vector->position.rotation_x >> ANGLE_QUADRANT_SHIFT) & 3) == 3) {
                SD_Call(AUDIO_PANEL_TURN);
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                transition->label_shown ^= 1;
                transition->label_pending ^= 1;
            }
            break;
        }
        if (transition->label_pending != 0) {
            if (transition->label_shown != 0) {
                flag_optional_object_for_removal(transition->tables.nodes[HUD_TURN_LABEL_NODE].draw_commands);
                copy_cached_hud_rectangle_to_fixed_position();
                layout = transition->tables.blocks;
                label_length = strlen(transition->label_text);
                layout[HUD_TURN_LABEL_NODE].fields.x = ((3 - (label_length / 2)) * 6) + 0xA4;
                transition->tables.nodes[HUD_TURN_LABEL_NODE].draw_commands = create_label_glyph_entries(transition->label_text, HUD_TURN_LABEL_STYLE);
                if (transition->tables.nodes[HUD_TURN_LABEL_NODE].draw_commands == 0) {
                    return;
                }
                transition->label_pending = 0;
            } else {
                flag_optional_object_for_removal(transition->tables.nodes[HUD_TURN_LABEL_NODE].draw_commands);
                transition->tables.nodes[HUD_TURN_LABEL_NODE].draw_commands = 0;
                transition->cached_hp = 0;
                transition->cached_max_hp = 0;
                copy_menu_vram_block();
                transition->label_pending = 0;
            }
        }
        block_for_r = node->block;
        block_for_g = block_for_r;
        block_for_b = block_for_r;
        angle = &node->vector->position.rotation_x;
        phase_offset = ANGLE_QUARTER_TURN - ((*angle - ANGLE_QUARTER_TURN) & ANGLE_HALF_TURN_MASK);
        if ((*angle & ANGLE_HALF_TURN_MASK) < ANGLE_QUARTER_TURN) {
            shade = (phase_offset >> 4) - 0x80;
        } else {
            shade = (phase_offset >> 3) - 0x80;
        }
        block_for_r->fields.color.c.r = block_for_g->fields.color.c.g = block_for_b->fields.color.c.b = shade;
        shade_source = node->block;
        paired_color = transition->tables.nodes[HUD_TURN_LABEL_NODE].block;
        paired_shade = shade_source->fields.color.c.r;
        paired_color->fields.color.c.r = paired_color->fields.color.c.g = paired_color->fields.color.c.b = paired_shade;
        flag_or_delay = transition->turn_delay;
        if (flag_or_delay == 0) {
            rotation_x = &node->vector->position.rotation_x;
            *rotation_x += 0x80;
            paired_angle = &transition->tables.nodes[HUD_TURN_LABEL_NODE].vector->position.rotation_x;
            *paired_angle += 0x80;
            transition->turn_frames--;
            if (transition->turn_frames == 0) {
                transition->turn_stage = DISPLAY_TURN_FIRST_QUARTER;
                node->vector->position.rotation_x = 0;
                transition->tables.nodes[HUD_TURN_LABEL_NODE].vector->position.rotation_x = ANGLE_HALF_TURN;
                neutral_shade = COLOR_NEUTRAL_LEVEL;
                color_reset = node->block;
                color_reset->fields.color.c.r = color_reset->fields.color.c.g = color_reset->fields.color.c.b = neutral_shade;
                paired_color_reset = transition->tables.nodes[HUD_TURN_LABEL_NODE].block;
                paired_color_reset->fields.color.c.r = paired_color_reset->fields.color.c.g =
                    paired_color_reset->fields.color.c.b = neutral_shade;
            }
        } else {
            transition->turn_delay = flag_or_delay - 1;
        }
    }
    if (transition->label_shown == 0) {
        hp = primary_actor_record->creature.hp;
        if (hp != transition->cached_hp) {
            draw_hud_number_tall(hp, transition->cached_hp, 3, 0x1CA, 0x19C, HUD_NUMBER_PAD_ZERO);
        }
        max_hp = primary_actor_record->creature.max_hp;
        if (max_hp != transition->cached_max_hp) {
            draw_hud_number_short(max_hp, transition->cached_max_hp, 3, 0x1DA, 0x1A4, HUD_NUMBER_PAD_ZERO);
        }
    }
}
