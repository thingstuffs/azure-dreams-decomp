#include "common.h"
#include "shared/object_node.h"
#include "shared/fade_effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"

/* Create an effect at a randomized offset from its parent and initialize its state. */
void create_jittered_child_effect(ObjectNodeHeader *parent, s32 effect_value, s16 effect_size, s16 offset_x, s16 offset_y,
                   s16 offset_z) {
    ObjectNodeHeader *effect;
    SpriteFrameState *state;
    DampedFadeBody *effect_data;
    ObjectPosition *transform;
    s16 jitter;
    s16 coordinate;

    effect = allocate_list_node(0x211, parent);
    if (effect != 0) {
        effect->update_callback = advance_damped_effect_and_expire;
        jitter = rand() & 7;
        coordinate = parent->position->x.w.i + offset_x;
        coordinate -= 3;
        coordinate += jitter;
        effect->position->x.w.i = coordinate;
        jitter = rand() & 7;
        coordinate = parent->position->y.w.i + offset_y;
        coordinate -= 3;
        coordinate += jitter;
        effect->position->y.w.i = coordinate;
        jitter = rand() & 7;
        coordinate = parent->position->z.w.i + offset_z;
        coordinate -= 3;
        coordinate += jitter;
        effect->position->z.w.i = coordinate;
        effect->sprite->depth_bias = 0;
        state = effect->sprite;
        effect_data = NODE_BODY(effect);
        state->flags = state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        effect->sprite->tpage_abr = BLEND_ADD;
        transform = effect->position;
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        effect_data->remaining = effect_size;
        effect_data->total = effect_size;
        register_node(effect, child_particle_draw_address);
        effect_data->base_color.word = effect_value;
        effect_data->output = effect_value;
    }
}
