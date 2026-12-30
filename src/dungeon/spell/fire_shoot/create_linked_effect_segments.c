#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "sdk/libgte.h"

#include "engine/node/allocation.h"
#include "dungeon/item/position.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/spell/heat_wave.h"

#include "dungeon/effect/sprite.h"

/* Creates up to sixteen linked effect segments at the given position. */
void *create_linked_effect_segments(ObjectPosition *position) {
    GpuRectBuffer setup_params;
    s32 segment_index;
    s32 alloc_flags;
    s16 angle;
    u16 x;
    u16 y;
    u16 z;
    ObjectNodeHeader **list_head;
    ObjectPosition *coords;
    FollowingColorEffect *segment_state;
    ObjectNodeHeader *segment;
    SpriteFrameState *render_state;
    ObjectNodeHeader *previous_segment;

    previous_segment = NULL;
    angle = compute_planar_heading(view_reference_entity.x.w.i, view_reference_entity.y.w.i, position->x.w.i,
                                   position->y.w.i);
    for (segment_index = 0; segment_index < 0x10; segment_index++) {
        alloc_flags = NODE_WITH_SPRITE;
        if (segment_index != 0) {
            alloc_flags = NODE_WITH_SPRITE | NODE_EVICTABLE;
        }
        list_head = previous_segment ? &previous_segment->next : &scene_object_list_anchor.next;
        segment = alloc_list_node(alloc_flags, list_head);
        segment_state = NODE_BODY(segment);
        if (segment != NULL) {
            coords = segment->position;
            segment->update_callback = update_following_color_blend_effect;
            x = position->x.w.i;
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            y = position->y.w.i;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            z = position->z.w.i;
            coords->z.w.i = z;
            coords->velocity_z.w.i = z;
            render_state = segment->sprite;
            render_state->source = &linked_effect_segment_sprite_commands;
            render_state->scale_x = render_state->scale_y = ONE / 2;
            segment_state->steps = 0x10;
            if (segment_index == 0) {
                segment_state->target_x = coords->x.w.i + (rcos(angle) >> 5);
                segment_state->target_y = coords->y.w.i + (rsin(angle) >> 5);
                segment_state->target_z = coords->z.w.i - 64;
                compute_direction_angles_between_points(coords->x.w.i, coords->y.w.i, coords->z.w.i,
                                                        segment_state->target_x, segment_state->target_y,
                                                        segment_state->target_z, &segment_state->rotation.vx);
                setup_params.words[0] = RECT_WORD(832, 288);
                setup_params.words[1] = RECT_WORD(32, 32);
                draw_textured_ellipse(&shared_effect_ellipse_parameters, &setup_params, ELLIPSE_CLEAR_RECT,
                                      ELLIPSE_OPAQUE);
            }
            segment_state->node = previous_segment;
            previous_segment = segment;
            segment_state->brightness_bias = segment_index;
        } else {
            return previous_segment;
        }
    }
    return segment;
}
