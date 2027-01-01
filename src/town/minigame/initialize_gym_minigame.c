#include "shared/object_node.h"
#include "shared/game_state.h"
#include "town/minigame.h"
#include "town/minigame/gym.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/vector.h"
#include "engine/node.h"
#include "town/minigame/object.h"
#include "town/scene.h"
#include "town/data.h"

/* The mesh_index argument of create_gym_mesh_object selects a rotating gym model. */
enum GymMesh {
    GYM_CENTER_MESH = 0x34, /* Rotate the center mesh about the Y axis */
    GYM_CORNER_MESH = 0x35, /* Rotate the four corner meshes about the X axis */
};

/* Sets up the gym minigame: its controller, mesh objects and a sprite object, and raises a high score below 20 to
 * 20. */
/* The dispatcher passes four explicit zero arguments. */
s32 create_gym_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3) {
    ObjectPosition position;
    ObjectNodeHeader *node;
    s32 slot;
    GymState *parent_link;
    SpriteFrameState *render_record;
    const u8 *interaction_script;
    GymPhaseSpriteBody *phase_sprite;

    parent_link = NULL;
    interaction_script = gym_empty_interaction_script;
    if (GAME_STATE->gym_high_score < 20) {
        GAME_STATE->gym_high_score = 20;
    }

    node = alloc_flagged_object_node(NODE_SPRITE);
    if (node != NULL) {
        parent_link = NODE_BODY(node);
        node->update_callback = &update_gym_minigame;
    }

    position.x.v = WORLD_UNITS(896);
    position.y.v = WORLD_UNITS(608);
    position.z.v = WORLD_UNITS(-96);
    create_gym_mesh_object(&position, GYM_CENTER_MESH, rotate_gym_mesh_y, parent_link);

    position.z.v = WORLD_UNITS(-32);
    for (slot = 3; slot >= 0; slot--) {
        if ((slot >> 1) != 0) {
            position.x.v = WORLD_UNITS(624);
        } else {
            position.x.v = WORLD_UNITS(1168);
        }
        if (slot & 1) {
            position.y.v = WORLD_UNITS(736);
        } else {
            position.y.v = WORLD_UNITS(992);
        }
        create_gym_mesh_object(&position, GYM_CORNER_MESH, rotate_gym_mesh_x, parent_link);
    }

    node = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (node != NULL) {
        node->update_callback = &toggle_gym_sprite_by_scene_phase;
        phase_sprite = NODE_BODY(node);
        register_node(node, project_sprite_chain);

        render_record = node->sprite;
        render_record->scale_x = render_record->scale_y = ONE;
        render_record->source = &gym_sprite_source;
        render_record->frame_index = 0;
        render_record->frame_ticks = 0;
        render_record->color.word = COLOR_NEUTRAL;
        phase_sprite->interaction_script = interaction_script;

        init_scene_collider_face_no_carry(&phase_sprite->scene_node,
                                          node->position,
                                          &gym_phase_sprite_collision_bounds);

        node->position->x.v = WORLD_UNITS(896);
        node->position->y.v = WORLD_UNITS(960);
        node->position->z.v = 0;
        phase_sprite->controller = parent_link;
    }

    return 0;
}
