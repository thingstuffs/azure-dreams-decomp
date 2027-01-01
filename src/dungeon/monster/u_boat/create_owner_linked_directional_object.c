#include "dungeon/monster/u_boat/create_owner_linked_directional_object.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/shade.h"
#include "dungeon/monster/u_boat.h"

/* Copies the owner's sprite and position into a tracked directional display with a view-dependent depth
 * offset. */
void create_owner_linked_directional_object(ActorRecord *owner_data, ObjectPosition *source_position,
                                            SpriteFrameState *source_sprite) {
    ObjectNodeHeader *object;
    OwnerFacingEffectBody *body;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    u8 *direction_table;

    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    body = NODE_BODY(object);
    if (object != NULL) {
        u16 scale_x;
        u16 scale_y;

        body->action_timer = 120;
        object->update_callback = update_u_boat_sprite_copy;
        body->owner = NODE_HEADER(owner_data);
        body->view_sector = owner_data->creature.facing;
        body->facing = owner_data->creature.facing;
        sprite = object->sprite;

        *sprite = *source_sprite;

        register_node(object, project_sprite_chain);
        direction_table = u_boat_linked_effect_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, owner_data->creature.facing);

        position = object->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;

        scale_x = source_sprite->scale_x;
        sprite->scale_x = scale_x;
        scale_y = source_sprite->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_y = scale_y;
        sprite->depth_bias =
            view_direction_depth_biases[VIEW_DIRECTION(owner_data->creature.facing)] * 4;
        owner_data->tail.scratch.u_boat.sprite_copy_count++;
        create_tracked_effect(object, TRACKED_SHADOW_STANDARD, &sprite->frameTable, &body->facing);
    }
}
