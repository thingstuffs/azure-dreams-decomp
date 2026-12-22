#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libgte.h"
#include "engine/node.h"



/* Creates sixteen radial effect segments around the supplied position. */
void create_multi_form_segment_ring(ObjectPosition *origin) {
    s32 origin_z;
    s32 start_angle;
    s32 end_x;
    s32 start_x;
    s32 end_z;
    s16 unit_scale;
    s32 initial_count;
    s8 color_level = 0;
    s32 end_angle;
    s32 segment_index;
    void (*effect_handler)(MultiFormSegmentRingBody *, ObjectPosition *, SpriteFrameState *);
    ObjectNodeHeader **effect_slot;
    SpriteFrameState *appearance;
    MultiFormSegmentRingBody *effect_data;
    ObjectNodeHeader *effect;
    ObjectPosition *position;

    segment_index = 0;
    effect_handler = &emit_multi_form_ring_geometry;
    effect_slot = multi_form_ring_segments;
    end_angle = 0x100;
    do {
        effect = allocate_flagged_object_node(0x12);
        if (effect != 0) {
            effect_data = NODE_BODY(effect);
            initial_count = 0x32;
            effect_data->phase_timer = initial_count;
            effect_data->sound_timer = initial_count;
            effect->update_callback = effect_handler;
            register_node(effect, project_sprite_chain);
            appearance = effect->sprite;
            appearance->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            appearance->tpage_abr = 0x20;
            appearance->flags |= 0x80;
            position = effect->position;
            position->x.v = (s32) origin->x.v;
            position->y.v = (s32) origin->y.v;
            origin_z = origin->z.v;
            position->y.w.i = (u16) (((u16)(position->y.w.i)) - 0x440);
            position->z.v = origin_z;
            effect_data->vertices[1][2] = -0x40;
            effect_data->vertices[0][2] = -0x40;
            effect_data->vertices[3][2] = 0;
            effect_data->vertices[2][2] = 0;
            start_angle = segment_index << 8;
            end_x = (s32) (rcos(end_angle) << 5) >> 0xC;
            effect_data->vertices[2][0] = (s16) end_x;
            effect_data->vertices[0][0] = end_x;
            start_x = (s32) (rcos(start_angle) << 5) >> 0xC;
            effect_data->vertices[3][0] = (s16) start_x;
            effect_data->vertices[1][0] = (s16) start_x;
            end_z = (s32) (rsin(end_angle) << 5) >> 0xC;
            effect_data->vertices[2][1] = (s16) end_z;
            effect_data->vertices[0][1] = (s16) end_z;
            unit_scale = (s32) (rsin(start_angle) << 5) >> 0xC;
            effect_data->vertices[3][1] = (s16) unit_scale;
            effect_data->vertices[1][1] = (s16) unit_scale;
            appearance = effect->sprite;
            color_level = 0x40;
            appearance->color.c.r = color_level;
            appearance->scale_y = 0x1000;
            appearance->scale_x = 0x1000;
            appearance->color.c.g = color_level;
            appearance->color.c.b = color_level;
            effect_data->base_r = appearance->color.c.r;
            effect_data->base_g = appearance->color.c.g;
            effect_data->base_b = appearance->color.c.b;
            *effect_slot = effect;
        }
        effect_slot++;
        segment_index += 1;
        end_angle += 0x100;
    } while (segment_index < 0x10);
}
