#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/mesh.h"
#include "engine/node/registration.h"


/*
 * Allocates a type-0x212 sprite with a random 12-bit angle, radius 0x20, and nonpositive random Z
 * offset modulo 32 around effect_position_source. Selects update_expanding_fade_effect and registers sprite
 * projection.
 */
void create_expand_fade_sprite_effect(void)
{
    s32 axis_offset;
    s32 angle_random;
    s32 height_random;
    s32 axis_factor;
    s16 height_or_shade;
    s32 angle_quotient;
    s32 height_quotient;
    ExpandingFadeEffectBody *motion;
    ObjectNodeHeader *obj;
    obj = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (obj != 0) {
        SpriteFrameState *render_data;
        SpriteSourceEntry *render_config;
        ObjectPosition *position;
        FixedVector3 *origin;

        motion = NODE_BODY(obj);
        obj->update_callback = &update_expanding_fade_effect;
        motion->age = 0;
        motion->radius = 0x20;
        angle_random = rand();
        angle_quotient = angle_random;
        angle_quotient = angle_random / 4096;
        motion->angle = angle_random % 4096;
        height_random = rand();
        height_quotient = height_random;
        height_quotient /= 32;
        height_or_shade = (height_quotient << 5) - height_random;
        render_config = expand_fade_sprite_source;
        motion->height_offset = height_or_shade;
        render_data = obj->sprite;
        render_data->color.c.b = (height_or_shade = COLOR_NEUTRAL_LEVEL);
        render_data->color.c.r = render_data->color.c.g = height_or_shade;
        select_record_entry_and_value(render_data, render_config, 0);
        render_data->scale_x = render_data->scale_y = ONE / 8;
        render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        render_data->tpage_abr |= BLEND_ADD;
        position = obj->position;
        axis_offset = (rsin(motion->angle) >> 4) * motion->radius;
        position->x.v = effect_position_source->x.v + (axis_offset << 8);
        axis_factor = rcos(motion->angle);
        axis_offset = (axis_factor >> 4) * motion->radius;
        origin = effect_position_source;
        position->y.v = origin->y.v + (axis_offset << 8);
        position->z.w.i = origin->z.w.i + motion->height_offset;
        register_node(obj, project_sprite_chain);
    }
}
