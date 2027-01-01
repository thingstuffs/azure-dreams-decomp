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

/* Only slots below PARTICLE_GRID_PARENT_LIMIT extend the trail. Retraction starts on the 16th tick after the line sees the release flag. */
void emit_particle_then_wait_for_path_release(GradientLineParticleBody *effect, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    u16 height_offset;
    s16 radius;
    ObjectPosition *origin;
    s32 angle;

    staged_fade_count++;
    switch (effect->phase) {
    case GRADIENT_LINE_EXTEND:
        sprite->depth_bias += 128;
        if (sprite->depth_bias < 257) {
            break;
        }
        sprite->depth_bias = GRADIENT_LINE_FULL_BLEND;
        if (effect->slot < PARTICLE_GRID_PARENT_LIMIT) {
            origin = position;
            angle = effect->angle;
            radius = effect->radius;
            radius -= radius >> 3;
            effect->radius = radius;
            height_offset = effect->height_offset;
            height_offset += 128;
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
            sprite->depth_bias = -GRADIENT_LINE_FULL_BLEND;
            effect->delay = 16;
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
        sprite->depth_bias += 128;
        if (sprite->depth_bias >= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        break;
    }
    sprite->color.c.r = 0x20;
    sprite->color.c.g = 0xE0;
    sprite->color.c.b = 0x40;
    create_effect_object_groups(position->x.w.i, position->y.w.i, position->z.w.i);
}
