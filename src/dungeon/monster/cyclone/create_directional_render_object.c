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

/* Create a half-size sprite at the given origin with the source palette and animation, facing relative to the
 * camera. It grows after a delay. */
ObjectNodeHeader *create_directional_render_object(ActorRecord *actor, ObjectPosition *origin,
                                                   SpriteFrameState *source_sprite) {
    SpriteFrameState *render_data;
    DirectionalRenderObjectBody *object_state;
    ObjectNodeHeader *object;
    ObjectPosition *effect_position;
    u16 clut;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &grow_object_after_delay;
        register_node(object, project_sprite_chain);
        object_state = NODE_BODY(object);
        object_state->facing_angle =
            actor->creature.facing;
        render_data = object->sprite;
        render_data->animation_resource =
            source_sprite->animation_resource;
        clut = source_sprite->clut;
        render_data->color.word = COLOR_NEUTRAL;
        render_data->scale_x = render_data->scale_y = ONE / 2;
        render_data->clut = clut;
        select_sprite_entry(
            render_data,
            cyclone_view_direction_entries[VIEW_DIRECTION(object_state->facing_angle)],
            0);
        effect_position = object->position;
        *effect_position = *origin;
        return object;
    }
    return NULL;
}
