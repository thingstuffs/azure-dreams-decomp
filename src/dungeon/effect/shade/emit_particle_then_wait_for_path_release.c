#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade/staged_fade_data.h"
#include "dungeon/effect/shade/row_quad_colors.h"


/* Runs one particle of a trail: it spawns the next one, waits for the release flag and is removed shortly after. */
void emit_particle_then_wait_for_path_release(GradientLineParticleBody *effect, ObjectPosition *transform, SpriteFrameState *visual) {
    u16 height_offset;
    s16 radius;
    ObjectPosition *origin;
    s32 angle;

    staged_fade_count++;
    switch (effect->phase) {
    case GRADIENT_LINE_EXTEND:
        visual->depth_bias += 0x80;
        if (visual->depth_bias < 0x101) {
            break;
        }
        visual->depth_bias = GRADIENT_LINE_FULL_BLEND;
        if (effect->slot < PARTICLE_GRID_PARENT_LIMIT) {
            origin = transform;
            angle = effect->angle;
            radius = effect->radius;
            radius -= radius >> 3;
            effect->radius = radius;
            height_offset = effect->height_offset;
            height_offset += 0x80;
            effect->height_offset = height_offset;
            create_radial_shaded_line_segment(origin, angle,
                effect->radius, height_offset,
                &NODE_HEADER(effect)->next);
        }
        effect->phase++;
        if (effect->slot == PARTICLE_GRID_RELEASE_SLOT) {
            path_effect_release_flag = 1;
        }
        break;
    case GRADIENT_LINE_WAIT_RELEASE:
        if (path_effect_release_flag != 0) {
            visual->depth_bias = -GRADIENT_LINE_FULL_BLEND;
            effect->delay = 0x10;
            effect->phase++;
        }
        break;
    case GRADIENT_LINE_HOLD:
        effect->delay--;
        if (effect->delay > 0) {
            break;
        }
        effect->phase++;
    /* fallthrough */
    case GRADIENT_LINE_RETRACT:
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
