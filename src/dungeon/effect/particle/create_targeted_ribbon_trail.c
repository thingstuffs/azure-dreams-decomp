#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "slus.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct {
    s16 values[8][3][3];
} LocalPositionTable;

extern LocalPositionTable ribbon_trail_start_offsets;
extern u8 D_80167C74[];
extern s16 ribbon_vertices[][8][2][3];

/* Create a direction- and color-selected effect and initialize its vertices. */
void create_targeted_ribbon_trail(ActorRecord *source, ObjectPosition *origin, void *unused,
                   ObjectPosition *target, s32 input_color_mode)
{
    LocalPositionTable positions;
    ObjectNodeHeader *object;
    TargetedRibbonBody *payload;
    SpriteFrameState *render;
    ObjectPosition *effect_position;
    register ActorRecord *held_source;
    s32 mode;
    s32 vertex_sentinel;
    u32 intensity;
    s32 pair_index;
    s32 vertex_index;
    s32 axis;
    u16 color_mode;

    color_mode = (u16)input_color_mode;
    held_source = source;
    positions = ribbon_trail_start_offsets;
    object = allocate_flagged_object_node(0x212);
    if (object != NULL) {
        payload = NODE_BODY(object);
        payload->ticks_left = 0x50;
        payload->unk_1A = 0x50;
        payload->ribbon_index = color_mode;
        payload->target = target;
        object->update_callback = D_80167C74;
        register_node(object, project_sprite_chain);

        render = object->sprite;
        intensity = 0x60;
        render->tpage_abr = intensity;
        render->flags |= 0x8C;

        effect_position = object->position;
        effect_position->x.v = origin->x.v;
        effect_position->y.v = origin->y.v;
        effect_position->z.v = origin->z.v;

        vertex_sentinel = -1;
        payload->vertices[0][0] = vertex_sentinel;
        payload->vertices[1][0] = 1;
        payload->vertices[3][0] = 1;
        payload->vertices[2][0] = vertex_sentinel;
        payload->vertices[0][2] = -0x14;
        payload->vertices[1][2] = -0x14;
        payload->vertices[2][2] = -0x14;
        payload->vertices[3][2] = -0x14;

        render = object->sprite;
        render->scale_y = 0x1000;
        render->scale_x = 0x1000;
        render->color.c.b = intensity;
        render->color.c.g = intensity;
        render->color.c.r = intensity;

        mode = (s16)color_mode;
        if (mode == 0) {
            render->color.c.r = 0xC0;
        }
        if (mode == 1) {
            render->color.c.g = 0xC0;
        }
        if (mode == 2) {
            render->color.c.b = 0xC0;
        }

        payload->velocity_x =
            positions.values[((u16)held_source->facing >> 9) & 7][mode][0] * 0x50000;
        payload->velocity_y =
            positions.values[((u16)held_source->facing >> 9) & 7][mode][1] * 0x50000;
        payload->velocity_z =
            positions.values[((u16)held_source->facing >> 9) & 7][mode][2] << 19;
        select_record_entry_and_value(render, ribbon_sprite_entries, 0);

        pair_index = 0;
        do {
            vertex_index = 0;
            do {
                axis = 0;
                do {
                    ribbon_vertices[payload->ribbon_index]
                    [pair_index][vertex_index][axis] =
                        payload->vertices[vertex_index][axis];
                    axis++;
                } while (axis < 3);
                vertex_index++;
            } while (vertex_index < 2);
            pair_index++;
        } while (pair_index < 8);
    }

    (void)unused;
}
