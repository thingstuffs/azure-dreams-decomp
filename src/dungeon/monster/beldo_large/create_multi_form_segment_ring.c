#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "dungeon/monster/beldo_large.h"
#include "sdk/libgte.h"
#include "engine/node.h"



/* Creates the sixteen segments of a ring centered -0x440 units on Y from the given position. */
void create_multi_form_segment_ring(ObjectPosition *origin) {
    s32 origin_z;
    s32 start_angle;
    s32 end_x;
    s32 start_x;
    s32 end_y;
    s16 start_y;
    s8 color_level = 0;
    s32 end_angle;
    s32 segment_index;
    void (*effect_handler)(MultiFormSegmentRingBody *, ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *appearance;
    MultiFormSegmentRingBody *effect_data;
    ObjectNodeHeader *effect;
    ObjectPosition *position;

    segment_index = 0;
    effect_handler = &emit_multi_form_ring_geometry;
    while (segment_index < BELDO_RING_SEGMENT_COUNT) {
        effect = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (effect != 0) {
            effect_data = NODE_BODY(effect);
            effect_data->phase_timer = 0x32;
            effect_data->sound_timer = 0x32;
            effect->update_callback = effect_handler;
            register_node(effect, project_sprite_chain);
            appearance = effect->sprite;
            appearance->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            appearance->tpage_abr = BLEND_ADD;
            appearance->flags |= SPRITE_HIDDEN;
            position = effect->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            origin_z = origin->z.v;
            position->y.w.i -= 0x440;
            position->z.v = origin_z;
            effect_data->vertices[1][2] = -0x40;
            effect_data->vertices[0][2] = -0x40;
            effect_data->vertices[3][2] = 0;
            effect_data->vertices[2][2] = 0;
            start_angle = segment_index << 8;
            end_angle = start_angle + 0x100;
            end_x = (rcos(end_angle) << 5) >> 0xC;
            effect_data->vertices[2][0] = end_x;
            effect_data->vertices[0][0] = end_x;
            start_x = (rcos(start_angle) << 5) >> 0xC;
            effect_data->vertices[3][0] = start_x;
            effect_data->vertices[1][0] = start_x;
            end_y = (rsin(end_angle) << 5) >> 0xC;
            effect_data->vertices[2][1] = end_y;
            effect_data->vertices[0][1] = end_y;
            start_y = (rsin(start_angle) << 5) >> 0xC;
            effect_data->vertices[3][1] = start_y;
            effect_data->vertices[1][1] = start_y;
            appearance = effect->sprite;
            color_level = 0x40;
            appearance->color.c.r = color_level;
            appearance->scale_x = appearance->scale_y = ONE;
            appearance->color.c.g = color_level;
            appearance->color.c.b = color_level;
            effect_data->base_r = appearance->color.c.r;
            effect_data->base_g = appearance->color.c.g;
            effect_data->base_b = appearance->color.c.b;
            multi_form_ring_segments[segment_index] = effect;
        }
        segment_index += 1;
    }
}
