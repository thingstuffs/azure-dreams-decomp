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

typedef struct {
    s16 h0;
    s16 pad2;
    void *p4;
    s32 w8;
    s16 hC;
    s16 hE;
    s16 h10;
    s16 h12;
    s16 h14;
    s16 h16;
    s32 pad18[4];
} Init40;


/* Initializes the interface owner, widgets, and sprite objects. */
s32 initialize_race_track_interface(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s32 widget_index;
    KeimaExitState *widget_params;
    s32 sprite_index;
    void (*sprite_handler)();
    SpriteFrameState *grid_sprite;
    ObjectNodeHeader *new_obj;
    SpriteFrameState *sprite_state;
    KeimaState *owner = 0;
    TownPlayerRecord *player;
    KeimaExitState widget_init;
    Init40 panel_init;
    RaceTrackTimeLabels widget_data = race_track_time_row_labels[0];
    s32 sprite_frames[8] = { 63, 64, 65, 66, 67, 67, 67, 67 };
    RaceTrackSpriteSources sprite_images = race_track_projected_sprite_source_pointers[0];
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    KeimaPathActor *child_data;
    TimedValueDecreaseObject *timed;
    s32 *timer;
    s32 index;
    s32 template_page;

    set_resident_bit(F_sbs10_pad21);
    set_resident_bit(F_sbs10_pad22);
    set_packed_2bit_flag(0xE, 0);

    obj = allocate_list_node(NODE_PLAIN_SPRITE, &scene_object_list_anchor.next);
    if (obj != 0) {
        owner = NODE_BODY(obj);
        owner->timer = 0x2D;
        obj->update_callback = update_race_track_minigame;
    }
    player = NODE_BODY(&scene_object_list_anchor);
    player->course = owner;
    func_80023DA0(owner);

    panel_init.hC = 0x10;
    panel_init.hE = 0x10;
    panel_init.h10 = 0x68;
    panel_init.h12 = 0x40;
    panel_init.h14 = 2;
    panel_init.h16 = 1;
    panel_init.w8 = 0x404040;
    panel_init.h0 = 0;
    panel_init.p4 = owner;
    func_80021120(fade_completed_race_track_color, &panel_init);

    index = 3;
    panel_init.hC = -2;
    panel_init.hE = -2;
    panel_init.h14 = 0;
    panel_init.h16 = 0;
    do {
        panel_init.w8 = (0x80 << (index * 8)) & 0xFFFFFF;
        panel_init.p4 = &owner->rec[index];
        func_80021120(update_object_state_and_size, &panel_init);
        index--;
    } while (index >= 0);

    widget_init.x = 0x14;
    widget_init.scale_y = 3;
    widget_init.flags = 0;
    widget_init.scale_x = 0x7C80;
    widget_init.color = COLOR_NEUTRAL;
    widget_init.phase = 0;
    widget_init.owner = owner;
    widget_index = 4;
    widget_params = &widget_init;
    while (widget_index >= 0) {
        void (*widget_handler)(KeimaExitState *);
        KeimaExitState *widget_args;
        widget_handler = remove_completed_race_track_object;
        widget_args = widget_params;
        widget_init.y = widget_index * 0xC + 0x14;
        widget_init.text = widget_data.labels[widget_index];
        func_8002108C(widget_handler, widget_args);
        widget_index--;
    }

    widget_init.x = 0x3C;
    timer = &GAME_STATE->keima_best_time;
    if (*timer == 0) {
        *timer = 0x258;
    }
    owner->times[4] = *timer;
    for (index = 4; index >= 0; index--) {
        RaceTrackTimeText *text_buffer = &race_track_time_text_buffers[index];
        *text_buffer = race_track_decimal_text_template[0];
        text_buffer->chars[7] = 0;
        widget_init.y = index * 0xC + 0x14;
        widget_init.text = text_buffer->chars;
        widget_init.value = &owner->times[index];
        func_8002108C(format_inactive_entry_value, &widget_init);
    }

    sprite_index = 7;
    sprite_handler = keima_sprite_callback;
    /* BYTES: The scale waits in the local of the later sprites; the constant or a local of its own changes the code. */
    sprite = (u8 *)ONE;
    while (sprite_index >= 0) {
        obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (obj != 0) {
            register_node(obj, draw_linked_lit_meshes);
            grid_sprite = obj->sprite;
            obj->update_callback = sprite_handler;
            grid_sprite->color.word = COLOR_NEUTRAL;
            grid_sprite->scale_x = (s16)sprite;
            grid_sprite->scale_y = (s16)sprite;
            grid_sprite->offset_x = (s16)sprite;
            grid_sprite->source = sprite_frames[sprite_index];
            obj->position->x.v = ((sprite_index >> 2) << 22) + 0x0FE00000;
            obj->position->y.v = ((sprite_index % 4) << 22) + 0x03E00000;
            obj->position->z.v = 0;
            timed = NODE_BODY(obj);
            timed->owner = owner;
        }
        sprite_index--;
    }

    for (index = 3; index >= 0; index--) {
        obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
        if (obj != 0) {
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            obj->update_callback = keima_sprite_callback;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            select_record_entry_and_value(sprite, sprite_images.entries[index], 0);
            sprite->clut = -CLUT_ROWS(1);
            obj->position->x.v = ((index >> 2) << 22) + 0x0FD00000;
            obj->position->y.v = ((index % 4) << 22) + 0x04100000;
            obj->position->z.v = WORLD_UNITS(-160);
            timed = NODE_BODY(obj);
            timed->owner = owner;
        }
    }

    for (index = 2; index >= 0; index--) {
        new_obj = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
        owner->node[index] = (KeimaPathActorNode *)new_obj;
        obj = new_obj;
        if (obj != 0) {
            obj->update_callback = update_path_following_actor;
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            obj->position->x.v = WORLD_UNITS(0x1000);
            obj->position->y.v = (index << 22) + 0x04200000;
            child_data = NODE_BODY(obj);
            obj->position->z.w.i = query_lowered_transform_position(obj->position);
            sprite->scale_x = sprite->scale_y = ONE;
            sprite_state = &reference_tile_object;
            sprite->animation_resource = sprite_state->animation_resource;
            child_data->facing = ANGLE_HALF_TURN;
            select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
            sprite->color.word = COLOR_NEUTRAL;
            sprite->clut = (index + 1) * 4;
            child_data->owner = owner;
            child_data->lane = index + 1;
        }
    }

    obj = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (obj != 0) {
        obj->update_callback = update_keima_view_actor_facing_and_frames;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        obj->position->x.v = WORLD_UNITS(0x1000);
        obj->position->y.v = WORLD_UNITS(0x3E0);
        child_data = NODE_BODY(obj);
        template_page = query_lowered_transform_position(obj->position);
        obj->position->z.w.i = template_page;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->animation_resource = reference_tile_object.animation_resource;
        child_data->facing = ANGLE_HALF_TURN;
        select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
        sprite->color.word = COLOR_NEUTRAL;
        child_data->owner = owner;
    }
    return 0;
}
