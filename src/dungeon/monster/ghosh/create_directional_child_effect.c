#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "dungeon/monster/ghosh.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/effect/screen.h"
#include "dungeon/monster/ghosh_frames.h"

#include "dungeon/effect/sprite/directional_depth_bias.h"

/* Creates a child effect with copied position and sprite data and direction-dependent appearance. */
void create_directional_child_effect(ActorRecord *parent_data, ObjectPosition *source_pos,
                                     SpriteFrameState *sprite_template) {
    ObjectNodeHeader *parent_object;
    SpriteFrameState *sprite;
    ActorRecord *effect_data;
    ObjectNodeHeader *effect_object;
    ObjectPosition *effect_pos;
    u16 scale_x;
    s32 direction_index;
    s32 parent_angle;
    s16 setup_mode;

    parent_object = NODE_HEADER(parent_data);
    effect_object = alloc_list_node(NODE_WITH_ANIMATION, &parent_object->next);
    effect_data = NODE_BODY(effect_object);
    if (effect_object != NULL) {
        effect_data->action_timer = 120;
        effect_object->update_callback = &sync_u_boat_child_sprite_with_parent;
        effect_data->tail.scratch.ghosh_child.parent = parent_object;
        effect_data->sprite_direction = parent_data->creature.facing;
        effect_data->creature.facing = parent_data->creature.facing;
        sprite = effect_object->sprite;
        *sprite = *sprite_template;
        register_node(effect_object, project_sprite_chain);
        SELECT_VIEW_FRAMES(sprite, ghosh_child_direction_frames, parent_data->creature.facing);
        effect_pos = effect_object->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
        scale_x = sprite_template->scale_x;
        sprite->scale_x = scale_x;
        sprite->scale_y = sprite_template->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        direction_index = g_game_work.view.camera_rotation.parts.viewAngle;
        parent_angle = parent_data->creature.facing;
        setup_mode = TRACKED_SHADOW_STANDARD;
        direction_index += parent_angle;
        direction_index += ANGLE_STEP / 2;
        direction_index >>= DIRECTION_SHIFT;
        direction_index &= DIRECTION_MASK;
        sprite->depth_bias = view_direction_depth_biases[direction_index] * 4;
        parent_data->tail.scratch.scene_u_boat.sprite_copy_count++;
        create_tracked_effect(effect_object, setup_mode, &sprite->frameTable, &effect_data->creature.facing);
    }
}
