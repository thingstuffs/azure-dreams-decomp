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

extern struct CollisionBounds snowball_actor_collision_bounds;

#include "slus.h"

/* Initializes the town display objects, panel lines, and image tiles. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_snowball_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    void **image_base;
    TownTextSpriteInit tile;
    SceneTileObject draw;
    SceneTileObject *draw_ptr;
    TownCollectionSequence *root_part;
    ObjectNodeHeader *object;
    TownCollectionActor *object_part;
    SpriteFrameState *object_data;
    s16 *filled_entry;
    s16 *zero_entry;
    void **images;
    s32 index;
    s32 initial_value;

    root_part = 0;
    SD_Call(0x704);
    set_resident_bit(0xA5);
    set_packed_2bit_flag(0x3D, 0);
    set_packed_2bit_flag(0x3E, 0);

    object = allocate_list_node(1, &scene_object_list_anchor.next);
    if (object != 0) {
        root_part = NODE_BODY(object);
        object->update_callback = update_collection_cutscene_step;
    }

    object = allocate_list_node(0x136, &scene_object_list_anchor.next);
    /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null root part
     * here; the low 64 KB is mapped on the console, so the store does not fault. */
    root_part->owner = object;
    if (object != 0) {
        object->update_callback = update_snowball_minigame_actor;
        register_node(object, project_sprite_chain);

        object_part = NODE_BODY(object);
        object_data = object->sprite;
        object->position->x.v = 0x03A00000;
        object->position->y.v = 0x01E00000;
        object->position->z.v = 0x00200000;
        object_part->sequence = root_part;
        object_data->scale_y = 0x1000;
        object_data->scale_x = 0x1000;
        select_record_entry_and_value(object_data, snowball_actor_jump_animation, 0);
        object_data->color.word = 0x00808080;
        init_scene_node_mode_2(object_part, object->position, &snowball_actor_collision_bounds);
    }

    index = 7;
    initial_value = 0x30;
    zero_entry = snowball_round_score_text;
    filled_entry = zero_entry + 7;
    zero_entry = snowball_round_scores;
    zero_entry += 7;
    do {
        *zero_entry = 0;
        *filled_entry = initial_value;
        filled_entry--;
        index--;
        zero_entry--;
    } while (index >= 0);

    draw_ptr = &draw;
    snowball_total_score_text[0] = 0x3020;
    draw.panel.x = 0x30;
    draw.panel.y = 0xA0;
    draw.panel.width = 0xE0;
    draw.panel.height = 0x22;
    draw.panel.blend_mode = 2;
    draw.panel.color = 0x404040;
    draw.state = 0;
    draw.delay = 0x10;
    draw.linked = root_part;
    draw.panel.flags |= 3;
    create_menu_line_object(D_8002017C, draw_ptr);

    draw.panel.x = 0x7A;
    draw.panel.y = 0x40;
    draw.panel.width = 0x50;
    draw.panel.height = 0x10;
    draw.panel.blend_mode = 2;
    draw.panel.color = 0;
    draw.state = 0;
    draw.delay = 0x10;
    draw.linked = root_part;
    draw.panel.flags |= 0xFFFD;
    create_menu_line_object(D_80020260, draw_ptr);

    draw.panel.y = 0xA2;
    draw.panel.width = 1;
    draw.panel.height = 0x1E;
    draw.panel.blend_mode = 0;
    draw.panel.color = 0x808080;
    draw.state = 0;
    draw.linked = root_part;
    index = 8;
    do {
        draw.panel.x = 0x60 + index * 0x10;
        create_menu_line_object(D_80020360, &draw);
        index--;
    } while (index >= 0);

    draw.panel.x = 0x32;
    draw.panel.y = 0xB0;
    draw.panel.width = 0xDC;
    draw.panel.height = 1;
    create_menu_line_object(D_80020360, &draw);

    tile.color = 0x808080;
    tile.x = 0x34;
    tile.y = 0xB6;
    tile.blend_mode = 3;
    tile.flags = 2;
    tile.clut = 0x7C80;
    tile.state = 0;
    tile.delay = 0x10;
    tile.owner = root_part;
    tile.text = snowball_scoreboard_row_label_pointer[0];
    create_text_sprite_object(retire_delayed_scene_text_on_completion, &tile);

    image_base = snowball_scoreboard_column_labels;

    images = image_base;
    tile.y = 0xA4;
    index = 8;
    do {
        tile.text = images[index];
        tile.x = 0x64 + index * 0x10;
        create_text_sprite_object(retire_delayed_scene_text_on_completion, &tile);
        index--;
    } while (index >= 0);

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
