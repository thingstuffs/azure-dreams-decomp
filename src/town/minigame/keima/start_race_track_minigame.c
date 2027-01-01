#include "script_symbols.h"
#include "town/minigame/image_labels.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/minigame/keima.h"
#include "town/player/record.h"
#include "town/map/directional_sprite_effect_g00644.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "engine/runtime.h"
#include "engine/util.h"
#include "engine/node/allocation.h"
#include "town/person/position.h"
#include "engine/node.h"
#include "slus.h"
#include "town/minigame.h"
#include "script_symbols.h"
#include "shared/monster_ids.h"
#include "engine/text.h"

#define KEIMA_GRID_MESH_COUNT 8

/* Race starting grid objects use the same row spacing and row count. */
#define KEIMA_GRID_ROWS 4 /* Place each column of starting meshes and sprites across the four lane rows */

/* Start the race with runner markers, time displays including the best time, course graphics and three
 * path-following racers. */
s32 start_race_track_minigame(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    LitMeshSprite *grid_mesh;
    ObjectNodeHeader *new_obj;
    KeimaState *owner = NULL;
    TownPlayerRecord *player;
    KeimaExitState widget_init;
    MenuLineBody panel_init;
    RaceTrackTimeLabels time_labels = race_track_time_row_labels[0];
    s32 mesh_indices[KEIMA_GRID_MESH_COUNT] = { 63, 64, 65, 66, 67, 67, 67, 67 };
    RaceTrackSpriteSources sprite_images = race_track_projected_sprite_source_pointers[0];
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    KeimaPathActor *racer;
    KeimaGallopMotion *display_body;
    s32 *best_time;
    s32 index;
    s16 marker_offset;

    set_resident_bit(F_sbs10_pad21);
    set_resident_bit(F_sbs10_pad22);
    set_packed_2bit_flag(MONSTER_NYUEL, CATALOG_MARK_AVAILABLE);

    obj = alloc_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (obj != NULL) {
        owner = NODE_BODY(obj);
        owner->timer = 45;
        obj->update_callback = update_race_track_minigame;
    }
    player = NODE_BODY(&scene_object_list_anchor);
    player->course = owner;
    func_80023DA0(owner);

    panel_init.panel.x = 16;
    panel_init.panel.y = 16;
    panel_init.panel.width = 104;
    panel_init.panel.height = 64;
    panel_init.panel.blend_mode = BLEND_RATE_SUBTRACT;
    panel_init.panel.flags = MENU_LINE_SEMI_TRANS;
    panel_init.panel.color = MINIGAME_PANEL_GRAY;
    panel_init.state = KEIMA_PANEL_WAIT_CLOSE;
    panel_init.owner = owner;
    create_menu_line_object_b(fade_completed_race_track_color, &panel_init);

    marker_offset = -2;
    panel_init.panel.x = marker_offset;
    panel_init.panel.y = marker_offset;
    panel_init.panel.blend_mode = BLEND_RATE_HALF;
    panel_init.panel.flags = 0;
    for (index = 3; index >= 0; index--) {
        panel_init.panel.color = (COLOR_NEUTRAL_LEVEL << (index * 8)) & 0xFFFFFF;
        panel_init.owner = &owner->runner_positions[index];
        create_menu_line_object_b(update_race_track_marker, &panel_init);
    }

    widget_init.x = 20;
    widget_init.blend_mode = BLEND_RATE_ADD_QUARTER;
    widget_init.flags = 0;
    widget_init.clut = GLYPH_BASE_CLUT;
    widget_init.color = COLOR_NEUTRAL;
    widget_init.phase = 0;
    widget_init.owner = owner;
    for (index = KEIMA_BEST_LAP_TIME; index >= 0; index--) {
        widget_init.y = index * 12 + 20;
        widget_init.text = time_labels.labels[index];
        create_text_sprite_object_b(remove_completed_race_track_object, &widget_init);
    }

    widget_init.x = 60;
    best_time = &GAME_STATE->keima_best_time;
    if (*best_time == 0) {
        *best_time = 0x258;
    }
    owner->times[KEIMA_BEST_LAP_TIME] = *best_time;
    for (index = KEIMA_BEST_LAP_TIME; index >= 0; index--) {
        RaceTrackTimeText *text_buffer = &race_track_time_text_buffers[index];
        *text_buffer = race_track_decimal_text_template[0];
        text_buffer->chars[7] = 0;
        widget_init.y = index * 12 + 20;
        widget_init.text = text_buffer->chars;
        widget_init.time = &owner->times[index];
        create_text_sprite_object_b(format_race_track_time_text, &widget_init);
    }

    for (index = 7; index >= 0; index--) {
        obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (obj != NULL) {
            register_node(obj, draw_linked_lit_meshes);
            grid_mesh = (LitMeshSprite *)obj->sprite;
            obj->update_callback = keima_sprite_callback;
            grid_mesh->color.word = COLOR_NEUTRAL;
            grid_mesh->scale[0] = ONE;
            grid_mesh->scale[1] = ONE;
            grid_mesh->scale[2] = ONE;
            grid_mesh->mesh_index = mesh_indices[index];
            obj->position->x.v = ((index >> 2) << 22) + WORLD_UNITS(4064);
            obj->position->y.v = ((index % KEIMA_GRID_ROWS) << 22) + WORLD_UNITS(992);
            obj->position->z.v = 0;
            display_body = NODE_BODY(obj);
            display_body->owner = owner;
        }
    }

    for (index = 3; index >= 0; index--) {
        obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (obj != NULL) {
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            obj->update_callback = keima_sprite_callback;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            select_record_entry_and_value(sprite, sprite_images.entries[index], 0);
            sprite->clut = -CLUT_ROWS(1);
            obj->position->x.v = ((index >> 2) << 22) + WORLD_UNITS(4048);
            obj->position->y.v = ((index % KEIMA_GRID_ROWS) << 22) + WORLD_UNITS(1040);
            obj->position->z.v = WORLD_UNITS(-160);
            display_body = NODE_BODY(obj);
            display_body->owner = owner;
        }
    }

    for (index = 2; index >= 0; index--) {
        new_obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
        owner->node[index] = (KeimaPathActorNode *)new_obj;
        obj = new_obj;
        if (obj != NULL) {
            obj->update_callback = update_path_following_actor;
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            obj->position->x.v = WORLD_UNITS(4096);
            obj->position->y.v = (index << 22) + WORLD_UNITS(1056);
            racer = NODE_BODY(obj);
            obj->position->z.w.i = query_ground_height(obj->position);
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->animation_resource = reference_tile_object.animation_resource;
            racer->facing = ANGLE_HALF_TURN;
            select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
            sprite->color.word = COLOR_NEUTRAL;
            sprite->clut = (index + 1) * 4;
            racer->owner = owner;
            racer->lane = index + KEIMA_FIRST_PATH_LANE;
        }
    }

    obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (obj != NULL) {
        obj->update_callback = update_keima_view_actor_facing_and_frames;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        obj->position->x.v = WORLD_UNITS(4096);
        obj->position->y.v = WORLD_UNITS(992);
        racer = NODE_BODY(obj);
        obj->position->z.w.i = query_ground_height(obj->position);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->animation_resource = reference_tile_object.animation_resource;
        racer->facing = ANGLE_HALF_TURN;
        select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
        sprite->color.word = COLOR_NEUTRAL;
        racer->owner = owner;
    }
    return 0;
}
