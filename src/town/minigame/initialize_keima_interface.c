#include "common.h"
#include "shared/game_state.h"
#include "town/minigame/keima.h"
#include "town/map/course.h"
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

typedef struct {
    s32 v[5];
} Word5;

typedef struct {
    s32 v[8];
} Word8;

typedef struct {
    s32 v[4];
} Word4;

/* One time readout's text: copied from race_track_decimal_text_template, ended at its last byte. */
typedef struct DecimalText {
    s8 chars[8];
} DecimalText;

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

typedef struct {
    s16 h0;
    s16 pad2;
    void *p4;
    void *p8;
    void *pC;
    s32 w10;
    s16 h14;
    s16 h16;
    s16 h18;
    s16 h1A;
    s16 h1C;
    s16 pad1E;
    s32 pad20[4];
} Init10;

#define AT(type, base, off) (*(type *)((u8 *)(base) + (off)))

extern Word5 D_80020100[];
extern Word8 D_80020114[];
extern Word4 D_80020134[];
extern DecimalText race_track_decimal_text_template[];
extern u8 D_800218E4[];
extern u8 keima_sprite_callback[];
extern u8 D_80023260[];
extern u8 D_80023A00[];
extern u8 D_80023C80[];
extern DecimalText D_80024310[];
extern u8 lit_mesh_renderer_address[];

extern void func_8002108C();
extern void func_80021120();
extern u8 D_80022FD8[];
extern void func_80023DA0();

/* Initializes the interface owner, widgets, and sprite objects. */
s32 initialize_race_track_interface(void) {
    KeimaState *owner = 0;
    TownCourseActor *player;
    Init10 widget_init;
    Init40 panel_init;
    Word5 widget_data = D_80020100[0];
    Word8 sprite_frames = D_80020114[0];
    Word4 sprite_images = D_80020134[0];
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    KeimaPathActor *child_data;
    TimedValueDecreaseObject *timed;
    s32 *timer;
    s32 index;
    s32 template_page;

    set_resident_bit(0x58D);
    set_resident_bit(0x58E);
    set_packed_2bit_flag(0xE, 0);

    obj = allocate_list_node(1, &scene_object_list_anchor.next);
    if (obj != 0) {
        owner = NODE_BODY(obj);
        owner->timer = 0x2D;
        obj->update_callback = D_800218E4;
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

    {
        index = 3;
        panel_init.hC = -2;
        panel_init.hE = -2;
        panel_init.h14 = 0;
        panel_init.h16 = 0;
        do {
            panel_init.w8 = (0x80 << (index * 8)) & 0xFFFFFF;
            panel_init.p4 = &owner->rec[index];
            func_80021120(D_80023C80, &panel_init);
            index--;
        } while (index >= 0);
    }

    {
        s32 widget_index;
        Init10 *widget_params;
        widget_init.h14 = 0x14;
        widget_init.h18 = 3;
        widget_init.h1C = 0;
        widget_init.h1A = 0x7C80;
        widget_init.w10 = 0x808080;
        widget_init.h0 = 0;
        widget_init.pC = owner;
        widget_index = 4;
        widget_params = &widget_init;
        do {
            void (*widget_handler)(KeimaExitState *);
            Init10 *widget_args;
            widget_handler = remove_completed_race_track_object;
            widget_args = widget_params;
            widget_init.h16 = widget_index * 0xC + 0x14;
            widget_init.p4 = (void *)((s32 *)&widget_init)[0x16 + widget_index];
            func_8002108C(widget_handler, widget_args);
            widget_index--;
        } while (widget_index >= 0);
    }

    widget_init.h14 = 0x3C;
    timer = &GAME_STATE->keima_best_time;
    if (*timer == 0) {
        *timer = 0x258;
    }
    owner->times[4] = *timer;
    index = 4;
    do {
        DecimalText *text_buffer = &D_80024310[index];
        *text_buffer = race_track_decimal_text_template[0];
        text_buffer->chars[7] = 0;
        widget_init.h16 = index * 0xC + 0x14;
        widget_init.p4 = text_buffer;
        widget_init.p8 = &owner->times[index];
        func_8002108C(D_80022FD8, &widget_init);
        index--;
    } while (index >= 0);

    {
        s32 sprite_index = 7;
        s32 handler_page = (s32)0x80020000;
        u8 *sprite_handler;
        SpriteFrameState *grid_sprite;
        sprite_handler = keima_sprite_callback;
        sprite = (u8 *)0x1000;
        do {
            obj = allocate_flagged_object_node(0x136);
            if (obj != 0) {
                register_node(obj, lit_mesh_renderer_address);
                grid_sprite = obj->sprite;
                obj->update_callback = sprite_handler;
                grid_sprite->color.word = 0x808080;
                grid_sprite->scale_x = (s16)sprite;
                grid_sprite->scale_y = (s16)sprite;
                grid_sprite->offset_x = (s16)sprite;
                grid_sprite->source = sprite_frames.v[sprite_index];
                obj->position->x.v = ((sprite_index >> 2) << 22) + 0x0FE00000;
                obj->position->y.v = ((sprite_index % 4) << 22) + 0x03E00000;
                obj->position->z.v = 0;
                timed = NODE_BODY(obj);
                timed->owner = owner;
            }
            sprite_index--;
        } while (sprite_index >= 0);
    }

    index = 3;
    do {
        obj = allocate_flagged_object_node(0x136);
        if (obj != 0) {
            register_node(obj, project_sprite_chain);
            sprite = obj->sprite;
            obj->update_callback = keima_sprite_callback;
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            sprite->color.word = 0x808080;
            select_record_entry_and_value(sprite, (void *)sprite_images.v[index], 0);
            sprite->clut = 0xFFC0;
            obj->position->x.v = ((index >> 2) << 22) + 0x0FD00000;
            obj->position->y.v = ((index % 4) << 22) + 0x04100000;
            obj->position->z.v = 0xFF600000;
            timed = NODE_BODY(obj);
            timed->owner = owner;
        }
        index--;
    } while (index >= 0);

    {
        ObjectNodeHeader *new_obj;
        TileObject *sprite_state;
        index = 2;
        do {
            new_obj = allocate_list_node(0x136, &scene_object_list_anchor.next);
            owner->node[index] = new_obj;
            obj = new_obj;
            if (obj != 0) {
                obj->update_callback = D_80023260;
                register_node(obj, project_sprite_chain);
                sprite = obj->sprite;
                obj->position->x.v = 0x10000000;
                obj->position->y.v = (index << 22) + 0x04200000;
                child_data = NODE_BODY(obj);
                obj->position->z.w.i = query_lowered_transform_position(obj->position);
                sprite->scale_y = 0x1000;
                sprite->scale_x = 0x1000;
                sprite_state = &reference_tile_object;
                sprite->animation_resource = sprite_state->render_attributes;
                AT(s16, child_data, 0x2A) = 0x800;
                select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
                sprite->color.word = 0x808080;
                sprite->clut = (index + 1) * 4;
                child_data->owner = owner;
                child_data->lane = index + 1;
            }
            index--;
        } while (index >= 0);
    }

    obj = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (obj != 0) {
        obj->update_callback = D_80023A00;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        obj->position->x.v = 0x10000000;
        obj->position->y.v = 0x03E00000;
        child_data = NODE_BODY(obj);
        template_page = query_lowered_transform_position(obj->position);
        obj->position->z.w.i = template_page;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->animation_resource = reference_tile_object.render_attributes;
        AT(s16, child_data, 0x2A) = 0x800;
        select_record_entry_and_value(sprite, town_directional_sprite_entries, 0);
        sprite->color.word = 0x808080;
        child_data->owner = owner;
    }
    return 0;
}
