#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade/staged_fade_data.h"


/* Advance the effect state, update its ramp and color, and apply its transform. */
void emit_particle_then_wait_for_path_release(GradientLineParticleBody *effect, ObjectPosition *transform, SpriteFrameState *visual) {
    s16 state;
    u16 rising_value;
    u16 ramp_or_red;
    u16 delay_left;
    u16 final_ramp;
    u16 decaying_value;
    void *call_transform;
    s32 base_value;

    staged_fade_count++;
    state = effect->phase;
    switch (state) {
    case 0:
        ramp_or_red = (u16) visual->depth_bias + 0x80;
        visual->depth_bias = ramp_or_red;
        if ((s16) ramp_or_red < 0x101) {
            break;
        }
        visual->depth_bias = 0x100U;
        if (effect->slot < 0x61) {
            call_transform = transform;
            base_value = effect->angle;
            decaying_value = effect->radius;
            decaying_value = (u16) (decaying_value - ((s32) (decaying_value << 0x10) >> 0x13));
            effect->radius = decaying_value;
            rising_value = effect->height_offset;
            rising_value += 0x80;
            effect->height_offset = rising_value;
            create_moving_fading_particle(call_transform, base_value,
                effect->radius, (s16) rising_value,
                &NODE_HEADER(effect)->next);
        }
        effect->phase++;
        if (effect->slot == 0x6F) {
            path_effect_release_flag.value = 1;
        }
        break;
    case 1:
        if (path_effect_release_flag.value != 0) {
            visual->depth_bias = -0x100;
            effect->delay = 0x10U;
            effect->phase++;
        }
        break;
    case 2:
        delay_left = effect->delay - 1;
        effect->delay = delay_left;
        if ((delay_left << 0x10) > 0) {
            break;
        }
        effect->phase++;
    case 3:
        final_ramp = (u16) visual->depth_bias + 0x80;
        visual->depth_bias = final_ramp;
        if ((s16) final_ramp >= 0) {
            NODE_HEADER(effect)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    default:
        break;
    }
    visual->color.c.r = 0x20;
    visual->color.c.g = 0xE0;
    visual->color.c.b = 0x40;
    create_effect_object_groups(transform->x.w.i, transform->y.w.i, transform->z.w.i);
}
