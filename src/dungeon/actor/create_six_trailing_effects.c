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
void *create_six_trailing_effects(s16 x, s16 y, s16 z, SpriteFrameState *source_sprite)
{
    SVECTOR position_offset;
    s32 object_index;

    ObjectPosition *coords;
    ObjectNodeHeader *object;
    SpriteFrameState *render;
    ObjectNodeHeader *list_head;

    list_head = NULL;
    render = (SpriteFrameState *)&position_offset;
    position_offset.vx = position_offset.vy = 0;
    /* BYTES: The address is parked in the sprite pointer; an address of its own changes the registers of the sprite set up below. */
    if (resolve_record_orientation_or_fallback(source_sprite->source, source_sprite, (SVECTOR *)render, 0) == 0) {
        position_offset.vz = (0 - entity_height_offsets[0]) + 0x10;
    }
    for (object_index = 0; object_index < 6; object_index++) {
        object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object != NULL) {
            s32 point_index;
            ActorTrailWork *state;

            object->update_callback = update_trailing_effect_animation;
            register_node(object, draw_linked_segment_aligned_quads);
            state = NODE_BODY(object);
            state->previous.x.w.i = x + position_offset.vx;
            state->previous.y.w.i = y + position_offset.vy;
            state->previous.z.w.i = z + position_offset.vz;
            coords = object->position;
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            coords->z.w.i = z - 0x100;
            coords->velocity_z.w.i = z - 0x100;
            render = object->sprite;
            render->scale_x = render->scale_y = ONE;
            render->source = &linked_effect_direction_entries[object_index];
            render->flags = render->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            state->target = &state->previous;
            state->timer = 0x20;
            state->shade_offset = object_index;
            for (point_index = 0; point_index < 8; point_index++) {
                state->history[point_index].x = coords->x.w.i;
                state->history[point_index].y = coords->y.w.i;
                state->history[point_index].z = coords->z.w.i;
            }
            state->follow = list_head;
            list_head = object;
        }
    }
    return object;
}

