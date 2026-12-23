#include "dungeon/monster/u_boat/create_owner_linked_directional_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/shade.h"
#include "dungeon/monster/u_boat.h"

/* Copies the owner's sprite and position into a tracked directional display with a view-dependent depth
 * offset. */
void create_owner_linked_directional_object(ActorRecord *owner_data, ObjectPosition *source_position, SpriteFrameState *source_sprite) {
    ObjectNodeHeader *object;
    OwnerFacingEffectBody *object_data;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    u8 *direction_table;

    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    object_data = NODE_BODY(object);
    if (object != 0) {
        u16 sprite_field_1c;
        u16 sprite_field_1e;

        object_data->unk_96 = 0x78;
        object->update_callback = update_owner_sprite_facing;
        object_data->owner = NODE_HEADER(owner_data);
        object_data->view_sector = owner_data->facing;
        object_data->facing = owner_data->facing;
        sprite = object->sprite;

        *sprite = *source_sprite;

        register_node(object, project_sprite_chain);
        direction_table = u_boat_linked_effect_direction_frames;
        sprite->frameTable = direction_table;
        select_sprite_entry(sprite,
            direction_table[VIEW_DIRECTION(owner_data->facing)], 0);

        position = object->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;

        sprite_field_1c = source_sprite->scale_x;
        sprite->scale_x = sprite_field_1c;
        sprite_field_1e = source_sprite->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_y = sprite_field_1e;
        sprite->depth_bias =
            view_direction_depth_biases[VIEW_DIRECTION(owner_data->facing)] * 4;
        owner_data->tail.scratch.u_boat.state++;
        create_tracked_effect(object, 0, &sprite->frameTable, &object_data->facing);
    }
}
