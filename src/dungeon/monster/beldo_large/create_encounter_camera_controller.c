#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"
#include "dungeon/monster/beldo_large/encounter_camera.h"







/* Creates Beldo's camera object, a hidden sprite that starts at the player's position and is run by
 * update_encounter_camera_focus. */
void create_encounter_camera_controller(void) {
    ObjectPosition *coords;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    EncounterCameraBody *camera;
    u16 render_flags;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != 0) {
        camera = NODE_BODY(object);
        camera->timer = 0;
        object->update_callback = &update_encounter_camera_focus;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        render_state->depth_bias = 0;
        coords = object->position;
        coords->x.v = view_reference_entity.x.v;
        coords->y.v = view_reference_entity.y.v;
        coords->z.v = view_reference_entity.z.v;
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_flags = render_state->flags;
        beldo_camera_object = object;
        render_state->flags = render_flags | SPRITE_HIDDEN;
        camera->sprite_source = encounter_sprite_texture_template;
        render_state->source = &camera->sprite_source;
    }
}
