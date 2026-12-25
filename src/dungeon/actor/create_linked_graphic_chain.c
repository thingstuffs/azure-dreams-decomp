#include "engine/node/allocation.h"
#include "dungeon/effect/oriented_mesh_quads_g00367.h"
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



/* Creates six linked objects at the source position and initializes their position histories. */

void *create_linked_graphic_chain(ObjectPosition *source_pos, ActorRecord *owner, s32 sprite_id, s16 effect_option) {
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
        object = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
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
        sprite->source = ((s16)sprite_id * 0xC) + &linked_graphic_sprite_entries;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        new_flags = sprite_flags;
        new_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->flags = new_flags;
        effect_state = NODE_BODY(object);
        effect_state->trail.owner = owner;
        effect_state->trail.target = (FixedVector3 *)source_pos;
        effect_state->trail.timer = 0x20;
        effect_state->trail.shade_offset = object_index;
        fixed_x = position->x.v;
        effect_state->trail.previous.x.v = fixed_x;
        effect_state->trail.position.x.v = fixed_x;
        fixed_y = position->y.v;
        effect_state->trail.previous.y.v = fixed_y;
        effect_state->trail.position.y.v = fixed_y;
        fixed_z = position->z.v;
        effect_state->trail.previous.z.v = fixed_z;
        effect_state->trail.position.z.v = fixed_z;
        for (history_index = 0; history_index < 8; history_index++) {
            effect_state->trail.history[history_index].x = position->x.w.i;
            effect_state->trail.history[history_index].y = position->y.w.i;
            effect_state->trail.history[history_index].z = position->z.w.i;
        }
        effect_state->trail.follow = previous_object;
        previous_object = object;
        effect_state->effect_option = effect_option;
    }
    return object;
}
