#include "shared/entity.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/rotating_quad.h"
#include "dungeon/effect/shade/row_quad_colors.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "dungeon/effect/shade_callbacks_api.h"


#include "dungeon/data.h"

/* Spawn quad effects at cell centers with randomized motion, then clear the pending count. */
void spawn_randomized_quad_effects(void) {
    RotatingQuadVertex *vertices;
    RotatingQuadVertex *diagonal;
    RotatingQuadVertex *below;
    RotatingQuadVertex *right;
    ObjectNodeHeader *effect;
    ObjectPosition *motion;
    SpriteFrameState *angles;
    RotatingFadeQuadBody *quad_data;
    s32 quad_index;
    s32 row_start;
    s32 next_column;
    s32 center_x;
    s32 center_y;
    s32 center_z;

    for (quad_index = 0; quad_index < particle_quad_count; quad_index++) {
        vertices = particle_quad_vertices;
        effect = allocate_flagged_object_node(0x202);
        if (effect != NULL) {
            effect->update_callback = update_rotating_effect_fade;
            register_node(effect, build_sorted_effect_quads);

            row_start = quad_index & ~0xF;
            next_column = (quad_index + 1) & 0xF;
            right = &vertices[row_start + next_column];
            below = vertices + (u32)(quad_index + 0x10);

            motion = effect->position;
            center_x = ((s16)vertices[quad_index].xy.parts.x + (s16)right->xy.parts.x + (s16)below->xy.parts.x + (s16)(diagonal = &vertices[row_start + 0x10 + next_column])->xy.parts.x) >> 2;
            center_y = ((s16)vertices[quad_index].xy.parts.y + (s16)right->xy.parts.y + (s16)below->xy.parts.y + (s16)diagonal->xy.parts.y) >> 2;
            center_z = ((s16)vertices[quad_index].z + (s16)right->z + (s16)below->z + (s16)diagonal->z) >> 2;
            motion->x.w.i = center_x;
            motion->y.w.i = center_y;
            motion->z.w.i = center_z;

            motion->velocity_x.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_y.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_z.v = ((rand() & 0xF) - 8) << 0x10;

            angles = effect->sprite;
            angles->angle_x = (rand() & 0x1FF) - 0x100;
            angles->angle_y = (rand() & 0x1FF) - 0x100;

            quad_data = NODE_BODY(effect);
            quad_data->frames_left = 0x20;
            /* BYTES: Copy the source vector XY as a single word. */
            quad_data->vertices[0].xy.word = vertices[quad_index].xy.word;
            quad_data->vertices[0].z = vertices[quad_index].z;
            quad_data->vertices[1].xy.word = right->xy.word;
            quad_data->vertices[1].z = right->z;
            quad_data->vertices[2].xy.word = D_80026648[quad_index].xy.word;
            quad_data->vertices[2].z = below->z;
            quad_data->vertices[3].xy.word = D_80026648[row_start + next_column].xy.word;
            quad_data->vertices[3].z = diagonal->z;

            /* BYTES: Using the named color member for both stores changes their setup. */
            if ((quad_index % 32) < 0x10) {
                *(s32 *)((u8 *)quad_data + 0x54) = row_quad_top_color;
                quad_data->colors[1].word = row_quad_bottom_color;
            } else {
                *(s32 *)((u8 *)quad_data + 0x58) = row_quad_top_color;
                quad_data->colors[0].word = row_quad_bottom_color;
            }
        }
    }
    particle_quad_count = 0;
}

