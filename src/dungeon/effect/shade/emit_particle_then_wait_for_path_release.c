#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade/staged_fade_data.h"


/* Runs one particle of a trail: it spawns the next one, waits for the release flag and is removed shortly after. */
void emit_particle_then_wait_for_path_release(GradientLineParticleBody *effect, ObjectPosition *transform, SpriteFrameState *visual) {
    u16 rising_value;
    s16 decaying_value;
    void *call_transform;
    s32 base_value;

    staged_fade_count++;
    switch (effect->phase) {
    case 0:
        visual->depth_bias += 0x80;
        if (visual->depth_bias < 0x101) {
            break;
        }
        visual->depth_bias = 0x100;
        if (effect->slot < 0x61) {
            call_transform = transform;
            base_value = effect->angle;
            decaying_value = effect->radius;
            decaying_value -= decaying_value >> 3;
            effect->radius = decaying_value;
            rising_value = effect->height_offset;
            rising_value += 0x80;
            effect->height_offset = rising_value;
            create_radial_shaded_line_segment(call_transform, base_value,
                effect->radius, rising_value,
                &NODE_HEADER(effect)->next);
        }
        effect->phase++;
        if (effect->slot == 0x6F) {
            path_effect_release_flag = 1;
        }
        break;
    case 1:
        if (path_effect_release_flag != 0) {
            visual->depth_bias = -0x100;
            effect->delay = 0x10;
            effect->phase++;
        }
        break;
    case 2:
        effect->delay--;
        if (effect->delay > 0) {
            break;
        }
        effect->phase++;
    /* fallthrough */
    case 3:
        visual->depth_bias += 0x80;
        if (visual->depth_bias >= 0) {
            NODE_MARK_REMOVE(effect);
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
