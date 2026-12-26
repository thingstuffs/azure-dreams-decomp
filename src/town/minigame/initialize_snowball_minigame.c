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

/* Initializes the town display objects, panel lines, and image tiles. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    void **image_base;
    TextGlyphBody tile;
    MenuLineBody draw;
    MenuLineBody *draw_ptr;
    TownCollectionSequence *root_part;
    ObjectNodeHeader *object;
    TownCollectionActor *object_part;
    SpriteFrameState *object_data;
    s32 index;
    s32 initial_value;

    root_part = 0;
    SD_Call(0x704);
    set_resident_bit(F_minigame_tyu);
    set_packed_2bit_flag(0x3D, 0);
    set_packed_2bit_flag(0x3E, 0);

    object = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (object != 0) {
        root_part = NODE_BODY(object);
        object->update_callback = update_collection_cutscene_step;
    }

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null root part
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    root_part->owner = object;
    if (object != 0) {
        object->update_callback = update_snowball_minigame_actor;
        register_node(object, project_sprite_chain);

        object_part = NODE_BODY(object);
        object_data = object->sprite;
        object->position->x.v = WORLD_UNITS(0x3A0);
        object->position->y.v = WORLD_UNITS(0x1E0);
        object->position->z.v = WORLD_UNITS(32);
        object_part->sequence = root_part;
        object_data->scale_x = object_data->scale_y = ONE;
        select_record_entry_and_value(object_data, snowball_actor_jump_animation, 0);
        object_data->color.word = COLOR_NEUTRAL;
        init_scene_node_mode_2(&object_part->scene, object->position, &snowball_actor_collision_bounds);
    }

    index = 7;
    /* The starting texts of the scores are stored as one number each: "0" and its end here, a blank and "0" below. For the
     * text of four bytes, strcpy, memcpy, the copy of a record and a store for each character give other code; for the
     * text of two bytes, strcpy does. */
    initial_value = 0x30;
    do {
        snowball_round_scores[index] = 0;
        *(s16 *)snowball_round_score_text[index] = initial_value;
        index--;
    } while (index >= 0);

    draw_ptr = &draw;
    *(s32 *)snowball_total_score_text = 0x3020;
    draw.panel.x = 0x30;
    draw.panel.y = 0xA0;
    draw.panel.width = 0xE0;
    draw.panel.height = 0x22;
    draw.panel.blend_mode = BLEND_RATE_SUBTRACT;
    draw.panel.color = 0x404040;
    draw.state = 0;
    draw.timer = 0x10;
    draw.owner = root_part;
    draw.panel.flags |= MENU_LINE_SEMI_TRANS | MENU_LINE_HIDDEN;
    create_menu_line_object(fade_delayed_scene_tile_on_completion, draw_ptr);

    draw.panel.x = 0x7A;
    draw.panel.y = 0x40;
    draw.panel.width = 0x50;
    draw.panel.height = 0x10;
    draw.panel.blend_mode = BLEND_RATE_SUBTRACT;
    draw.panel.color = 0;
    draw.state = 0;
    draw.timer = 0x10;
    draw.owner = root_part;
    draw.panel.flags |= 0xFFFD;
    create_menu_line_object(fade_scene_tile_across_terminal_phase, draw_ptr);

    draw.panel.y = 0xA2;
    draw.panel.width = 1;
    draw.panel.height = 0x1E;
    draw.panel.blend_mode = BLEND_RATE_HALF;
    draw.panel.color = COLOR_NEUTRAL;
    draw.state = 0;
    draw.owner = root_part;
    for (index = 8; index >= 0; index--) {
        draw.panel.x = 0x60 + index * 0x10;
        create_menu_line_object(show_delayed_scene_tile_until_complete, &draw);
    }

    draw.panel.x = 0x32;
    draw.panel.y = 0xB0;
    draw.panel.width = 0xDC;
    draw.panel.height = 1;
    create_menu_line_object(show_delayed_scene_tile_until_complete, &draw);

    tile.color = COLOR_NEUTRAL;
    tile.x = 0x34;
    tile.y = 0xB6;
    tile.blend_mode = BLEND_RATE_ADD_QUARTER;
    tile.flags = 2;
    tile.clut = CLUT_ID(0, 498);
    tile.state = 0;
    tile.timer = 0x10;
    tile.owner = root_part;
    tile.text = snowball_scoreboard_row_label_pointer[0];
    create_text_sprite_object(retire_delayed_scene_text_on_completion, &tile);

    image_base = snowball_scoreboard_column_labels;

    tile.y = 0xA4;
    for (index = 8; index >= 0; index--) {
        tile.text = image_base[index];
        tile.x = 0x64 + index * 0x10;
        create_text_sprite_object(retire_delayed_scene_text_on_completion, &tile);
    }

    tile.x = 0xF4;
    tile.y = 0xB6;
    tile.text = snowball_total_score_text;
    create_text_sprite_object(tick_summed_scene_value_text, &tile);

    tile.x = 0x7E;
    tile.y = 0x44;
    tile.text = snowball_banner_text_pointer[0];
    create_text_sprite_object(retire_scene_text_after_terminal_phase, &tile);
    return 0;
}
