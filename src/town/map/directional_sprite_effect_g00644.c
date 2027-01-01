/* Move a sprite in a camera-relative direction or repeat its animation in place after a pause. */
#include "engine/graphics/sprite_animation.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/map/directional_sprite_effect_g00644.h"
#include "shared/object_flags.h"
#include "town/map.h"

#include "shared/object_node.h"/* Creates an effect at the supplied position with directional motion and initializes its sprite. */
#include "town/scene.h"
s32 create_directional_sprite_effect(const ObjectPosition *position, s16 angle) {
    s32 position_z;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    GameWork *world_state = &g_game_work;
    ObjectPosition *effect_position;

    effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s16 angle_short;
        s32 start_velocity_x;
        s32 initial_scale;
        SpriteSourceEntry *sprite_table;
        void *source;

        effect->update_callback = &move_directional_sprite_effect;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        effect_position = effect->position;
        effect_position->x.v = position->x.v;
        effect_position = effect->position;
        effect_position->y.v = position->y.v;
        effect_position = effect->position;
        position_z = position->z.v;

        angle_short = angle;
        effect_position->z.v = position_z;
        effect->position->velocity_x.v =
            (rcos(angle_short + world_state->view.camera_rotation.parts.viewAngle) * 0x30);
        effect->position->velocity_y.v =
            (rsin(angle_short + world_state->view.camera_rotation.parts.viewAngle) * 0x30);

        initial_scale = ONE;
        sprite->scale_x = sprite->scale_y = initial_scale;
        start_velocity_x = effect->position->velocity_x.v;
        if (start_velocity_x > 0) {
            sprite->flags |= SPRITE_FLIP_X;
        }
        sprite_table = town_directional_sprite_entries;
        sprite->frame_entry = sprite_table;
        source = sprite_table->source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->source = source;
    }
    return 0;
}

/* Animates the sprite effect, moves it in X and Y and flags it for removal once the animation loops or ends. */
void move_directional_sprite_effect(void *object_data, ObjectPosition *position, SpriteFrameState *sprite) {
    advance_sprite_animation_and_textures(sprite);
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(object_data);
    }
}

/* Waits 60 updates, plays the sprite animation to its end, selects entry 0 again and repeats. */
void update_directional_sprite_loop(TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    switch (object->phase) {
    case 0:
        object->timer = 60;
        object->phase++;
    /* fallthrough */
    case 1:
        object->timer--;
        if (object->timer <= 0) {
            object->phase++;
            return;
        }
        return;
    case 2:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            select_record_entry_and_value(sprite, &town_directional_sprite_entries, 0);
            object->phase = 0;
        }
        break;
    }
}

/* Sets up a looping sprite object: its update and draw callbacks, interaction script, first sprite entry and
 * collider. */
void init_directional_sprite_loop(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = &update_directional_sprite_loop;
    object->state_callback = NULL;
    register_node(NODE_HEADER(object), project_sprite_chain);
    object->creation_argument.script = directional_sprite_loop_interaction_script_pointer;
    select_record_entry_and_value(sprite, &town_directional_sprite_entries, 0);
    init_scene_node_mode_1(&object->collider.head, position, town_map_actor_bounds);
}
