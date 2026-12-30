/* periodic action effect. */
#include "town/player/periodic_action_effect_g00533.h"
#include "town/player.h"
#include "engine/window.h"
#include "town/player/motion.h"
#include "shared/pad_state.h"
#include "town/player/position.h"

/* Updates actor height, emits periodic effects, and handles the active state. */
void update_actor_with_periodic_effect(TownPlayerRecord *actor, ObjectPosition *position,
                                       struct SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    s16 surface_height;
    s16 step_sound_timer;
    ObjectPosition *effect_pos;
    s32 state_flags;
    s16 effect_timer;

    resolve_collision_axis_order(position);
    step_perpendicular_to_input(position);
    surface_height = query_capped_surface_height(position, &position_query_scratch);
    if ((surface_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            init_action_object(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, surface_height, &position_query_scratch);
    }
    effect_timer = actor->timer - 1;
    actor->timer = effect_timer;
    if (effect_timer <= 0) {
        actor->timer = scale_random_by_limit(4) + 3;
        periodic_effect_position.x.v = position->x.v;
        effect_pos = &periodic_effect_position;
        effect_pos->y.v = position->y.v;
        effect_pos->z.v = position->z.v - WORLD_UNITS(80);
        spawn_radial_effect_objects(effect_pos, &periodic_radial_effect_spread,
                                    (scale_random_by_limit(2) & 0xFFFF) + 2);
    }
    state_flags = game_work->controller.held;
    if ((state_flags & PAD_DIRECTIONS) && (state_flags & PAD_CIRCLE)) {
        step_sound_timer = --actor->step_sound_timer;
        play_periodic_sound(step_sound_timer, 8);
        store_input_angle(actor);
        accelerate_toward_input_angle(position);
        return;
    }
    start_player_animation_before_standing(actor, position, sprite);
}

/* When the animation finishes, select the periodic action frames and restore update_actor_with_periodic_effect. Run
 * that update on every call. */
void update_player_periodic_effect_and_check_anim_done(TownPlayerRecord *player, ObjectPosition *position,
                                                       struct SpriteFrameState *sprite) {
    if (sprite->flags & SPRITE_ANIM_DONE) {
        dispatch_selected_entry_if_nonzero(periodic_action_direction_frames, player, sprite);
        player->action_callback = &update_actor_with_periodic_effect;
    }
    update_actor_with_periodic_effect(player, position, sprite);
}
