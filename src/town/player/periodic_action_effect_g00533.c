/* periodic action effect. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009408C. */
#include "town/player/periodic_action_effect_g00533.h"
#include "town/player.h"
#include "engine/window.h"
#include "town/player/motion.h"
#include "town/player/position.h"

/* Updates actor height, emits periodic effects, and handles the active state. */
void update_actor_with_periodic_effect(TownPlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s16 surface_height;
    s16 action_timer;
    s32 *effect_pos;
    s32 state_flags;
    u16 effect_timer;

    resolve_collision_axis_order(position);
    step_perpendicular_to_input(position);
    surface_height = query_capped_surface_height(position, &position_query_scratch);
    if ((surface_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(actor, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(position, surface_height, &position_query_scratch);
    }
    effect_timer = ((u16)actor->timer) - 1;
    actor->timer = effect_timer;
    if ((effect_timer << 0x10) <= 0) {
        actor->timer = (u16)(scale_random_by_limit(4) + 3);
        periodic_effect_position = position->x.v;
        effect_pos = &periodic_effect_position;
        ((S_800917EC_2 *)effect_pos)->unk_04 = position->y.v;
        ((S_800917EC_2 *)effect_pos)->unk_08 =
            position->z.v + 0xFFB00000;
        spawn_radial_effect_objects(effect_pos, periodic_radial_effect_spread,
                      (scale_random_by_limit(2) & 0xFFFF) + 2);
    }
    state_flags = state->buttons;
    if ((state_flags & 0xF000) && (state_flags & 0x20)) {
        action_timer = actor->step_sound_timer - 1;
        actor->step_sound_timer = (u16)action_timer;
        play_periodic_sound(action_timer, 8);
        store_input_angle(actor);
        accelerate_toward_input_angle(position);
        return;
    }
    init_flagged_action_fallback(actor, position, sprite);
}

/* Resets the handler when state flags are set, then invokes the base handler. */
void reset_action_handler_on_flag(TownPlayerRecord *handler_slot, ObjectPosition *context, struct SpriteFrameState *state) {
    if (state->flags & 0x6000) {
        dispatch_selected_entry_if_nonzero((s32 *) &periodic_action_direction_frames, handler_slot, state);
        handler_slot->action_callback = &update_actor_with_periodic_effect;
    }
    update_actor_with_periodic_effect(handler_slot, context, state);
}
