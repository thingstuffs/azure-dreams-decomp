#include "common.h"
#include "dungeon/effect/shade.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/fade_effect.h"
#include "sdk/libc.h"
#include "engine/node.h"

#include "engine/node/allocation.h"

#include "dungeon/data.h"
#include "dungeon/effect/mesh.h"
#include "shared/direction.h"

/* Spawn an effect offset from the source with randomized directional velocity. */
void spawn_randomized_directional_effect(ObjectNodeHeader *parent, short angle, int base_color,
                                         int unused_particle_value) {
    ObjectPosition *pos_x;
    ObjectPosition *pos_y;
    ObjectPosition *velocity_x;
    ObjectPosition *velocity_y;
    ActorDirectionStep *direction;
    DampedFadeBody *effect_state;
    ObjectNodeHeader *effect;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = update_damped_effect_motion_and_fade;
        effect->position->x.w.i =
            parent->position->x.w.i;
        effect->position->y.w.i =
            parent->position->y.w.i;
        effect->position->z.w.i =
            parent->position->z.w.i - 20;
        direction = &actor_direction_step_pairs[FACING_DIRECTION(angle)];
        pos_x = effect->position;
        pos_x->x.w.i += direction->x * 16;
        pos_y = effect->position;
        pos_y->y.w.i += direction->y * 16;
        effect->sprite->depth_bias = 6;
        effect->position->velocity_x.v =
            ((rand() & 0x7FFF) - 0x4000) << 6;
        effect->position->velocity_y.v =
            ((rand() & 0x7FFF) - 0x4000) << 6;
        effect->position->velocity_z.v =
            ((rand() & 0x7FFF) - 0x4000) << 5;
        velocity_x = effect->position;
        velocity_x->velocity_x.v += direction->x * 0x160000;
        effect_state = NODE_BODY(effect);
        velocity_y = effect->position;
        velocity_y->velocity_y.v += direction->y * 0x160000;
        effect_state->angle = angle;
        effect_state->remaining = 7;
        effect_state->total = 7;
        register_node(effect, queue_projected_points_with_additive_blend);
        effect_state->base_color.word = base_color;
        effect_state->color = base_color;
    }
}
