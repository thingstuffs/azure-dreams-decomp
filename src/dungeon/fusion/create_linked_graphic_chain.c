#include "engine/node/allocation.h"
#include "dungeon/effect/oriented_mesh_quads.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/data.h"

#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/position.h"

/* Build a trail of up to six linked sprites, stopping if allocation fails. Start all eight history samples for each
 * sprite at the source position. */

ObjectNodeHeader *create_linked_graphic_chain(ObjectPosition *source_pos, ActorRecord *owner, s32 sprite_id,
                                              s16 is_fusion_result) {
    s32 object_index;
    s32 fixed_x;
    s32 fixed_y;
    s32 fixed_z;
    s32 history_index;
    u16 pos_x;
    u16 pos_y;
    u16 pos_z;
    u16 sprite_flags;
    s32 new_flags;
    SpriteFrameState *sprite;
    LinkedGraphicTrailBody *effect_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ObjectNodeHeader *previous_object;

    previous_object = NULL;
    for (object_index = 0; object_index < 6; object_index++) {
        object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
        if (object == NULL) {
            break;
        }
        object->update_callback = update_position_history_and_shading;
        register_node(object, draw_linked_oriented_mesh_quads);
        position = object->position;
        pos_x = source_pos->x.w.i;
        position->x.w.i = pos_x;
        position->velocity_x.w.i = pos_x;
        pos_y = source_pos->y.w.i;
        position->y.w.i = pos_y;
        position->velocity_y.w.i = pos_y;
        pos_z = source_pos->z.w.i;
        position->z.w.i = pos_z;
        position->velocity_z.w.i = pos_z;
        sprite = object->sprite;
        sprite_flags = sprite->flags;
        sprite->source = &linked_graphic_sprite_entries[(s16)sprite_id];
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        new_flags = sprite_flags;
        new_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->flags = new_flags;
        effect_state = NODE_BODY(object);
        effect_state->owner = owner;
        effect_state->target = source_pos;
        effect_state->timer = 32;
        effect_state->shade_offset = object_index;
        fixed_x = position->x.v;
        effect_state->previous.x.v = fixed_x;
        effect_state->position.x.v = fixed_x;
        fixed_y = position->y.v;
        effect_state->previous.y.v = fixed_y;
        effect_state->position.y.v = fixed_y;
        fixed_z = position->z.v;
        effect_state->previous.z.v = fixed_z;
        effect_state->position.z.v = fixed_z;
        for (history_index = 0; history_index < 8; history_index++) {
            effect_state->history[history_index].x = position->x.w.i;
            effect_state->history[history_index].y = position->y.w.i;
            effect_state->history[history_index].z = position->z.w.i;
        }
        effect_state->follow = previous_object;
        previous_object = object;
        effect_state->effect_option = is_fusion_result;
    }
    return object;
}
