#include "engine/node/allocation.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/data.h"

#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"



/* Creates six linked objects at the source position and initializes their position histories. */

void *create_linked_graphic_chain(ObjectPosition *source_pos, void *effect_value, s32 sprite_id, s16 effect_option) {
    s32 object_index;
    s32 sprite_index;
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
    u8 *page_base;

    previous_object = NULL;
    object_index = 0;
    page_base = &D_800260DC[0];
    sprite_index = (s16)sprite_id;
create_object:
    object = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = page_base;
        register_node(object, &linked_object_draw_address);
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
        sprite->source =  ((sprite_index * 0xC) + &linked_graphic_sprite_entries);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->tpage_abr = 0x60;
        new_flags = sprite_flags;
        new_flags |= 0xC;
        sprite->flags = new_flags;
        effect_state = NODE_BODY(object);
        effect_state->trail.owner = (ActorRecord *)effect_value;
        effect_state->trail.target = (TrailVector *)source_pos;
        effect_state->trail.timer.s = 0x20;
        effect_state->trail.shade_offset.s = object_index;
        fixed_x = position->x.v;
        effect_state->trail.previous.x.value = fixed_x;
        effect_state->trail.position.x.value = fixed_x;
        fixed_y = position->y.v;
        effect_state->trail.previous.y.value = fixed_y;
        effect_state->trail.position.y.value = fixed_y;
        fixed_z = position->z.v;
        effect_state->trail.previous.z.value = fixed_z;
        effect_state->trail.position.z.value = fixed_z;
        for (history_index = 0; history_index < 8; history_index++) {
            effect_state->trail.history[history_index].x = position->x.w.i;
            effect_state->trail.history[history_index].y = position->y.w.i;
            effect_state->trail.history[history_index].z = position->z.w.i;
        }
        effect_state->trail.follow = previous_object;
        previous_object = object;
        object_index += 1;
        effect_state->effect_option = effect_option;
        if (object_index >= 6) {

        } else {
            goto create_object;
        }
    }
    return object;
}
