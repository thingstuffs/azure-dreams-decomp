#include "common.h"
#include "shared/object_node.h"
#include "shared/fade_effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"


#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"

/* Creates a particle at an offset from the parent with a random velocity on all three axes and the given lifetime and
 * color. */
void create_random_velocity_child_effect(ObjectNodeHeader *parent, s32 state_value, s16 pair_value, s16 offset_x, s16 offset_y, s16 offset_z)
{
    DampedFadeBody *effect_data;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = advance_damped_effect_and_expire;
        effect->position->x.w.i = parent->position->x.w.i + offset_x;
        effect->position->y.w.i = parent->position->y.w.i + offset_y;
        effect->position->z.w.i = parent->position->z.w.i + offset_z;
        effect->sprite->depth_bias = 6;
        effect->position->velocity_x.v =
        (((rand() & 0x7FFF) - 0x4000) << 6);
        effect->position->velocity_y.v =
        (((rand() & 0x7FFF) - 0x4000) << 6);
        effect_data = NODE_BODY(effect);
        effect->position->velocity_z.v =
        (((rand() & 0x7FFF) - 0x4000) << 6);
        effect_data->remaining = pair_value;
        effect_data->total = pair_value;
        register_node(effect, child_particle_draw_address);
        effect_data->base_color.word = state_value;
        effect_data->color = state_value;
    }
}
