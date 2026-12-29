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
#include "shared/monster_ids.h"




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
    position_offset.vx = position_offset.vy = 0;
    if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &position_offset, 0) == 0) {
        position_offset.vz = (0 - entity_height_offsets[MONSTER_PLAYER]) + 0x10;
    }
    for (object_index = 0; object_index < 6; object_index++) {
        object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object != NULL) {
            s32 point_index;
            ActorTrailWork *trail;

            object->update_callback = update_trailing_effect_animation;
            register_node(object, draw_linked_segment_aligned_quads);
            trail = NODE_BODY(object);
            trail->destination.x.w.i = x + position_offset.vx;
            trail->destination.y.w.i = y + position_offset.vy;
            trail->destination.z.w.i = z + position_offset.vz;
            coords = object->position;
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            coords->z.w.i = z - 0x100;
            coords->velocity_z.w.i = z - 0x100;
            render = object->sprite;
            render->source = &linked_effect_direction_entries[object_index];
            render->scale_x = render->scale_y = ONE;
            render->flags = render->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            trail->target = &trail->destination;
            trail->timer = 0x20;
            trail->shade_offset = object_index;
            for (point_index = 0; point_index < 8; point_index++) {
                trail->history[point_index].x = coords->x.w.i;
                trail->history[point_index].y = coords->y.w.i;
                trail->history[point_index].z = coords->z.w.i;
            }
            trail->follow = list_head;
            list_head = object;
        }
    }
    return object;
}

