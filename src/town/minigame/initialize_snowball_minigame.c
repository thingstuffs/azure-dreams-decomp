#include "script_symbols.h"
#include "town/minigame/snowball.h"
#include "shared/entity.h"
#include "common.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "engine/util.h"
#include "town/minigame/object.h"
#include "town/minigame/position.h"
#include "town/minigame/state.h"


#include "slus.h"
#include "script_symbols.h"
#include "engine/text.h"

/* Sets up the snowball minigame: its controller, actor, score panel and text, with the round scores cleared. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    u8 **column_labels;
    TextGlyphBody text_template;
    MenuLineBody menu_tile;
    MenuLineBody *tile_template;
    TownCollectionSequence *sequence;
    ObjectNodeHeader *object;
    TownCollectionActor *actor;
    SpriteFrameState *sprite;
    s32 index;
    s32 zero_char;

    sequence = 0;
    SD_Call(AUDIO_FAMILIAR_MAGIC);
    set_resident_bit(F_minigame_tyu);
    set_packed_2bit_flag(CATALOG_FLAG_SNOWBALL_FIRST, CATALOG_MARK_AVAILABLE);
    set_packed_2bit_flag(CATALOG_FLAG_SNOWBALL_SECOND, CATALOG_MARK_AVAILABLE);

    object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        sequence = NODE_BODY(object);
        object->update_callback = update_snowball_minigame;
    }

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    /* BUG: Nothing here asks whether the root part was allocated. With the node pool exhausted, retail stores
     * through the null root part pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
    sequence->actor_node = object;
    if (object != 0) {
        object->update_callback = update_snowball_minigame_actor;
        register_node(object, project_sprite_chain);

        actor = NODE_BODY(object);
        sprite = object->sprite;
        object->position->x.v = WORLD_UNITS(0x3A0);
        object->position->y.v = WORLD_UNITS(0x1E0);
        object->position->z.v = WORLD_UNITS(32);
        actor->sequence = sequence;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, snowball_actor_jump_animation, 0);
        sprite->color.word = COLOR_NEUTRAL;
        init_scene_node_mode_2(&actor->scene, object->position, &snowball_actor_collision_bounds);
    }

    index = SNOWBALL_LAST_ROUND;
    /* The starting texts of the scores are stored as one number each: "0" and its end here, a blank and "0" below. For the
     * text of four bytes, strcpy, memcpy, the copy of a record and a store for each character give other code; for the
     * text of two bytes, strcpy does. */
    zero_char = SNOWBALL_ROUND_TEXT_ZERO;
    do {
        snowball_round_scores[index] = 0;
        *(s16 *)snowball_round_score_text[index] = zero_char;
        index--;
    } while (index >= 0);

    tile_template = &menu_tile;
    *(s32 *)snowball_total_score_text = SNOWBALL_TOTAL_TEXT_ZERO;
    menu_tile.panel.x = 0x30;
    menu_tile.panel.y = 0xA0;
    menu_tile.panel.width = 0xE0;
    menu_tile.panel.height = 0x22;
    menu_tile.panel.blend_mode = BLEND_RATE_SUBTRACT;
    menu_tile.panel.color = MINIGAME_PANEL_GRAY;
    menu_tile.state = 0;
    menu_tile.timer = 0x10;
    menu_tile.owner = sequence;
    menu_tile.panel.flags |= MENU_LINE_SEMI_TRANS | MENU_LINE_HIDDEN;
    create_menu_line_object(fade_delayed_scene_tile_on_completion, tile_template);

    menu_tile.panel.x = 0x7A;
    menu_tile.panel.y = 0x40;
    menu_tile.panel.width = 0x50;
    menu_tile.panel.height = 0x10;
    menu_tile.panel.blend_mode = BLEND_RATE_SUBTRACT;
    menu_tile.panel.color = 0;
    menu_tile.state = 0;
    menu_tile.timer = 0x10;
    menu_tile.owner = sequence;
    menu_tile.panel.flags |= 0xFFFD;
    create_menu_line_object(fade_scene_tile_across_terminal_phase, tile_template);

    menu_tile.panel.y = 0xA2;
    menu_tile.panel.width = 1;
    menu_tile.panel.height = 0x1E;
    menu_tile.panel.blend_mode = BLEND_RATE_HALF;
    menu_tile.panel.color = COLOR_NEUTRAL;
    menu_tile.state = 0;
    menu_tile.owner = sequence;
    for (index = SNOWBALL_TOTAL_COLUMN; index >= 0; index--) {
        menu_tile.panel.x = 0x60 + index * 0x10;
        create_menu_line_object(show_delayed_scene_tile_until_complete, &menu_tile);
    }

    menu_tile.panel.x = 0x32;
    menu_tile.panel.y = 0xB0;
    menu_tile.panel.width = 0xDC;
    menu_tile.panel.height = 1;
    create_menu_line_object(show_delayed_scene_tile_until_complete, &menu_tile);

    text_template.color = COLOR_NEUTRAL;
    text_template.x = 0x34;
    text_template.y = 0xB6;
    text_template.blend_mode = BLEND_RATE_ADD_QUARTER;
    text_template.flags = TEXT_HIDDEN;
    text_template.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
    text_template.state = 0;
    text_template.timer = 0x10;
    text_template.owner = sequence;
    text_template.text = snowball_scoreboard_row_label_pointer[0];
    create_text_sprite_object(retire_delayed_scene_text_on_completion, &text_template);

    column_labels = snowball_scoreboard_column_labels;

    text_template.y = 0xA4;
    for (index = SNOWBALL_TOTAL_COLUMN; index >= 0; index--) {
        text_template.text = column_labels[index];
        text_template.x = 0x64 + index * 0x10;
        create_text_sprite_object(retire_delayed_scene_text_on_completion, &text_template);
    }

    text_template.x = 0xF4;
    text_template.y = 0xB6;
    text_template.text = snowball_total_score_text;
    create_text_sprite_object(tick_summed_scene_value_text, &text_template);

    text_template.x = 0x7E;
    text_template.y = 0x44;
    text_template.text = snowball_banner_text_pointer[0];
    create_text_sprite_object(retire_scene_text_after_terminal_phase, &text_template);
    return 0;
}
