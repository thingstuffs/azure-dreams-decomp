#include "engine/scene.h"
#include "dungeon/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "dungeon/actor/animation.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor.h"




/* Create and link up to six objects with source-relative positions and initialized render data. */
void *create_six_trailing_effects(s16 x, s16 y, s16 z, SpriteFrameState *source)
{
    SVECTOR position_offset;
    void (*callback)(ActorTrailWork *, ObjectPosition *, SpriteFrameState *);
    SpritePartTexture *table_entry;
    s32 object_index;

    ObjectPosition *coords;
    ObjectNodeHeader *object;
    /* BYTES: Passing the offset vector directly changes sprite allocation code. */
    SpriteFrameState *render;
    ObjectNodeHeader *list_head;

    list_head = NULL;
    render = (SpriteFrameState *)&position_offset;
    position_offset.vx = position_offset.vy = 0;
    if (resolve_record_orientation_or_fallback(source->source, source, (SVECTOR *)render, 0) == 0) {
        position_offset.vz = (0 - entity_height_offsets[0]) + 0x10;
    }
    object_index = 0;
    callback = update_trailing_effect_animation;
    table_entry = linked_effect_direction_entries;
    do {
        object = allocate_list_node(0x212, &scene_object_list_anchor.next);
        if (object != NULL) {
            s32 point_index;
            ActorTrailWork *state;
            ActorTrailWork *trail;

            object->update_callback = callback;
            register_node(object, draw_linked_segment_aligned_quads);
            state = NODE_BODY(object);
            state->previous.x.parts.whole.s = (s16) (x + ((u16)position_offset.vx));
            state->previous.y.parts.whole.s = (s16) (y + ((u16)position_offset.vy));
            state->previous.z.parts.whole.s = (s16) (z + ((u16)position_offset.vz));
            coords = object->position;
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            coords->z.w.i = z - 0x100;
            coords->velocity_z.w.i = z - 0x100;
            render = object->sprite;
            render->scale_y = 0x1000;
            render->scale_x = 0x1000;
            render->source = table_entry;
            render->flags = (u16) (render->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            trail = NODE_BODY(object);
            trail->target = &state->previous;
            state->timer.s = 0x20;
            state->shade_offset.s = object_index;
            for (point_index = 0; point_index < 8; point_index++) {
                state->history[point_index].x = (u16) ((u16)(coords->x.w.i));
                state->history[point_index].y = (u16) ((u16)(coords->y.w.i));
                state->history[point_index].z = (u16) ((u16)(coords->z.w.i));
            }
            state->follow = list_head;
            list_head = object;
        }
        object_index += 1;
        table_entry += 1;
    } while (object_index < 6);
    return object;
}

