#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "records/Rec_func_800243C4_arg1.h"
#include "sdk/libgte.h"

extern struct DungeonParameters shared_effect_ellipse_parameters;
#include "engine/node/allocation.h"
#include "dungeon/item/position.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/shade/update_directional_actor_effect.h"
extern M2C_UNK linked_effect_segment_sprite_commands;
extern M2C_UNK D_80024728;

typedef struct S_80024ED4_2 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
    u8 pad_0C[0x2];
    u16 unk_0E;
    u8 pad_10[0x2];
    u16 unk_12;
    u8 pad_14[0x2];
    u16 unk_16;
} S_80024ED4_2;

typedef struct S_80024ED4_4 {
    u8 pad_00[0x8];
    void *unk_08;
    s16 direction_angles[3];
    u8 pad_12[0x2];
    s16 unk_14;
    s16 unk_16;
    s16 unk_18;
    u8 pad_1A[0x16];
    s16 unk_30;
    u8 pad_32[0x6];
    s16 unk_38;
} S_80024ED4_4;

/* Creates up to sixteen linked effect segments at the given position. */
void *create_linked_effect_segments(ObjectPosition *position) {
    GpuRectBuffer setup_params;
    s32 segment_index;
    s32 alloc_flags;
    s16 angle;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader **parent;
    S_80024ED4_2 *coords;
    S_80024ED4_4 *segment_state;
    ObjectNodeHeader *segment;
    SpriteFrameState *render_state;
    ObjectNodeHeader **previous_segment;

    previous_segment = NULL;
    segment_index = 0;
    angle = calculate_planar_heading(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position->x.w.i, position->y.w.i);
    do {
        alloc_flags = 0x12;
        if (segment_index != 0) {
            alloc_flags = 0x212;
        }
        parent = previous_segment;
        if (previous_segment == NULL) {
            parent = &scene_object_list_anchor.next;
        }
        segment = allocate_list_node(alloc_flags, parent);
        segment_state = NODE_BODY(segment);
        if (segment != NULL) {
            coords = segment->position;
            segment->update_callback = &D_80024728;
            x = (u16) position->x.w.i;
            coords->unk_02 = x;
            coords->unk_0E = x;
            y = (u16) position->y.w.i;
            coords->unk_06 = y;
            coords->unk_12 = y;
            z = position->z.w.i;
            coords->unk_0A = z;
            coords->unk_16 = z;
            render_state = segment->sprite;
            render_state->source = &linked_effect_segment_sprite_commands;
            render_state->scale_y = 0x800;
            render_state->scale_x = 0x800;
            segment_state->unk_30 = 0x10;
            if (segment_index == 0) {
                segment_state->unk_14 = (s16) (coords->unk_02 + (rcos(angle) >> 5));
                segment_state->unk_16 = (s16) (coords->unk_06 + (rsin(angle) >> 5));
                segment_state->unk_18 = (s16) (coords->unk_0A - 0x40);
                compute_direction_angles_between_points((s16) coords->unk_02, (s16) coords->unk_06, (s16) coords->unk_0A, segment_state->unk_14,
                    (s32) segment_state->unk_16, (s32) segment_state->unk_18, segment_state->direction_angles);
                setup_params.words[0] = 0x01200340;
                setup_params.words[1] = 0x200020;
                draw_textured_ellipse(&shared_effect_ellipse_parameters, &setup_params.rect, 1, 0);
            }
            segment_state->unk_08 = previous_segment;
            previous_segment = &segment->next;
            segment_state->unk_38 = segment_index;
        } else {
            return previous_segment;
        }
        segment_index++;
    } while (segment_index < 0x10);
    return segment;
}
