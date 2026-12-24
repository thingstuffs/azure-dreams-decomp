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




/* Creates linked town objects at fixed positions and initializes their display data. */
/* The dispatcher passes four explicit zero arguments. */
s32 initialize_gym_minigame(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3)
{
    ObjectPosition position;
    ObjectNodeHeader *node;
    s32 slot;
    GymState *parent_link;
    SpriteFrameState *render_record;
    const u8 *interaction_script;
    GymPhaseSpriteBody *object_data;

    parent_link = NULL;
    interaction_script = gym_empty_interaction_script;
    if (GAME_STATE->gym_high_score < 20) {
        GAME_STATE->gym_high_score = 20;
    }

    node = allocate_flagged_object_node(NODE_SPRITE);
    if (node != 0) {
        parent_link = NODE_BODY(node);
        node->update_callback = &update_gym_minigame;
    }

    position.x.v = 0x03800000;
    position.y.v = 0x02600000;
    position.z.v = 0xFFA00000;
    create_gym_mesh_object(&position, 0x34, rotate_gym_mesh_y, parent_link);

    position.z.v = 0xFFE00000;
    for (slot = 3; slot >= 0; slot--) {
        if ((slot >> 1) != 0) {
            position.x.v = 0x02700000;
        } else {
            position.x.v = 0x04900000;
        }
        if (slot & 1) {
            position.y.v = 0x02E00000;
        } else {
            position.y.v = 0x03E00000;
        }
        create_gym_mesh_object(&position, 0x35, rotate_gym_mesh_x, parent_link);
    }

    node = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (node != 0) {
        node->update_callback = &toggle_gym_sprite_by_scene_phase;
        object_data = NODE_BODY(node);
        register_node(node, project_sprite_chain);

        render_record = node->sprite;
        render_record->scale_x = render_record->scale_y = ONE;
        render_record->source = &gym_sprite_source;
        render_record->frame_index = 0;
        render_record->frame_ticks = 0;
        render_record->color.word = COLOR_NEUTRAL;
        object_data->interaction_script = interaction_script;

        init_scene_node_mode_3(&object_data->scene_node,
                      node->position,
                      &gym_phase_sprite_collision_bounds);

        node->position->x.v = 0x03800000;
        node->position->y.v = 0x03C00000;
        node->position->z.v = 0;
        object_data->controller = parent_link;
    }

    return 0;
}
