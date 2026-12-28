#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/globals.h"


/* Allocate and initialize an object with source direction, render properties, and copied data. */
ObjectNodeHeader *create_directional_render_object(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *source_sprite) {
    SpriteFrameState *render_data;
    DirectionalRenderObjectBody *object_state;
    ObjectNodeHeader *object;
    ObjectPosition *data_dst;
    u16 render_attr;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &grow_object_after_delay;
        register_node(object, project_sprite_chain);
        object_state = NODE_BODY(object);
        object_state->facing_angle =
            actor->creature.facing;
        render_data = object->sprite;
        render_data->animation_resource =
            source_sprite->animation_resource;
        render_attr = source_sprite->clut;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->scale_x = render_data->scale_y = ONE / 2;
        render_data->clut = render_attr;
        select_sprite_entry(
            render_data,
            cyclone_view_direction_entries[
                VIEW_DIRECTION(object_state->facing_angle)],
            0);
        data_dst = object->position;
        *data_dst = *origin;
        return object;
    }
    return NULL;
}
