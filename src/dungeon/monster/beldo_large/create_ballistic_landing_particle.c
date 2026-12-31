#include "dungeon/monster/baloon.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"

/* Creates a spark of the given color at the offset from the source, with random sideways speed and gravity;
 * update_landing_particle_fade takes it over. */
void create_ballistic_landing_particle(ObjectNodeHeader *source, s16 effect_param, s32 launch_color, s16 offset_x,
                                       s16 offset_y, s16 offset_z, s32 velocity_z) {
    s32 sprite_scale;
    SpriteFrameState *sprite;
    ScatterLandingSparksOnGridBody *effect_state;
    ObjectNodeHeader *effect;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (effect != NULL) {
        effect->update_callback = &update_landing_particle_fade;
        effect->position->x.w.i =
            (source->position->x.w.i + offset_x);
        effect->position->y.w.i =
            (source->position->y.w.i + offset_y);
        effect->position->z.w.i =
            (source->position->z.w.i + offset_z);
        effect_state = NODE_BODY(effect);
        effect_state->origin_x = source->position->x.w.i;
        effect_state->origin_y = source->position->y.w.i;
        effect_state->origin_z = source->position->z.w.i;
        effect->position->velocity_x.v = (((rand() & 0x7FFF) - 0x4000) * 8);
        effect->position->velocity_y.v = (((rand() & 0x7FFF) - 0x4000) * 8);
        effect->position->velocity_z.v = velocity_z + (-0x40000);
        effect_state->gravity = 0x10000;
        effect_state->unk_14 = effect_param;
        effect_state->ticks = 0;
        effect_state->unk_34 = 0;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->depth_bias = -4;
        sprite->flags &= ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite_scale = ONE / (random_below_limit(5) + 8);
        sprite->color.word = launch_color;
        sprite->scale_x = sprite->scale_y = sprite_scale;
        effect_state->launch_color = launch_color;
        effect_state->launch_color_copy = launch_color;
        effect_state->launch_color_copy_2 = launch_color;
        effect_state->sprite_template = particle_sprite_template;
        sprite->source = &effect_state->sprite_template;
    }
}
