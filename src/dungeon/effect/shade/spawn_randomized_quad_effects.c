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

#ifndef NULL
#define NULL 0
#endif

extern s16 D_80026476;
extern SVECTOR D_80026648[];

/* Spawn quad effects at cell centers with randomized motion, then clear the pending count. */
void spawn_randomized_quad_effects(void) {
    SVECTOR *vertices;
    SVECTOR *diagonal;
    SVECTOR *below;
    SVECTOR *right;
    ObjectNodeHeader *effect;
    ObjectPosition *motion;
    SpriteFrameState *angles;
    RotatingFadeQuadBody *quad_data;
    s32 quad_index;
    s32 row_start;
    s32 index_or_coord;
    s32 right_offset;
    s32 right_y;
    s32 below_y;
    s32 diagonal_y;
    s32 effect_or_x;
    s32 right_z;
    s32 below_z;
    s32 diagonal_z;
    s32 addr_or_coord;
    s32 rounded_index;
    u8 *count_page;

    for (quad_index = 0; quad_index < D_80026476; quad_index++) {
        vertices = particle_quad_vertices;
        effect = allocate_flagged_object_node(0x202);
        if (effect != NULL) {
            effect->update_callback = update_rotating_effect_fade;
            register_node(effect, build_sorted_effect_quads);

            row_start = quad_index & ~0xF;
            index_or_coord = (quad_index + 1) & 0xF;
            right_offset = (row_start + index_or_coord) * 8;
            right = (SVECTOR *)((unsigned long)right_offset + (unsigned long)vertices);
            below = (SVECTOR *)((unsigned long)((quad_index + 0x10) * 8) + (unsigned long)vertices);

            motion = effect->position;
            effect_or_x = (vertices[quad_index].vx + right->vx + below->vx + (diagonal = &vertices[row_start + 0x10 + index_or_coord])->vx) >> 2;
            right_y = (vertices[quad_index].vy + right->vy + below->vy + diagonal->vy) >> 2;
            below_y = (vertices[quad_index].vz + right->vz + below->vz + diagonal->vz) >> 2;
            motion->x.w.i = effect_or_x;
            motion->y.w.i = right_y;
            motion->z.w.i = below_y;

            motion->velocity_x.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_y.v = ((rand() & 0xF) - 8) << 0x10;
            motion->velocity_z.v = ((rand() & 0xF) - 8) << 0x10;

            angles = effect->sprite;
            angles->angle_x = (rand() & 0x1FF) - 0x100;
            angles->angle_y = (rand() & 0x1FF) - 0x100;

            quad_data = NODE_BODY(effect);
            quad_data->frames_left = 0x20;
            /* BYTES: Separate X and Y stores change the packed vertex copies. */
            *(s32 *)&quad_data->vertices[0] = *(s32 *)&vertices[quad_index];
            quad_data->vertices[0].z = vertices[quad_index].vz;
            *(s32 *)&quad_data->vertices[1] = *(s32 *)right;
            quad_data->vertices[1].z = right->vz;
            *(s32 *)&quad_data->vertices[2] = *(s32 *)&D_80026648[quad_index];
            quad_data->vertices[2].z = below->vz;
            *(s32 *)&quad_data->vertices[3] = *(s32 *)((u8 *)D_80026648 + right_offset);
            quad_data->vertices[3].z = diagonal->vz;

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
    D_80026476 = 0;
}

