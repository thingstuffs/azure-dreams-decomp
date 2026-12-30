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

static inline s16 jitter_by_three(s16 origin, s16 offset, s16 sample) {
    s16 coordinate = origin + offset - 3;

    return coordinate + sample;
}

/* Creates an additive particle near the parent, jittered on each axis, with the given color and lifetime. */
void create_jittered_child_effect(ObjectNodeHeader *parent, s32 color, s16 lifetime, s16 offset_x, s16 offset_y,
                                  s16 offset_z) {
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    DampedFadeBody *effect_data;
    ObjectPosition *transform;
    s16 jitter;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = update_damped_effect_motion_and_fade;
        jitter = rand() & 7;
        effect->position->x.w.i = jitter_by_three(parent->position->x.w.i, offset_x, jitter);
        jitter = rand() & 7;
        effect->position->y.w.i = jitter_by_three(parent->position->y.w.i, offset_y, jitter);
        jitter = rand() & 7;
        effect->position->z.w.i = jitter_by_three(parent->position->z.w.i, offset_z, jitter);
        effect->sprite->depth_bias = 0;
        sprite = effect->sprite;
        effect_data = NODE_BODY(effect);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect->sprite->tpage_abr = BLEND_ADD;
        transform = effect->position;
        transform->velocity_x.v = transform->velocity_y.v = transform->velocity_z.v = 0;
        effect_data->remaining = lifetime;
        effect_data->total = lifetime;
        register_node(effect, child_particle_draw_address);
        effect_data->base_color.word = color;
        effect_data->color = color;
    }
}
