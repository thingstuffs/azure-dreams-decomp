/* Actor action initializers that select handlers, counters, facing values, and sounds. */
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/player/object.h"
#include "dungeon/actor/object.h"
#include "town/player/record.h"
#include "town/player/input.h"


/*
 * Selects type_three_action_handler_table, installs update_movement_and_expire_state, and sets the
 * action count to 3.
 */
void initialize_action_object_type_three(TownPlayerRecord *record, void *ptr, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(type_three_action_handler_table, record, sprite);
    record->action_callback = update_movement_and_expire_state;
    record->timer = 3;
}

/*
 * Dispatches the mode-selected sound, sets the position's height step to 0xFFEF0000, selects action_state_direction_frames, and installs
 * update_actor_and_dispatch_state with count zero.
 */
void initialize_actor_action_state(TownPlayerRecord *record, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(action_state_direction_frames, record, sprite);
    record->action_callback = update_actor_and_dispatch_state;
    record->timer = 0;
}

/* Installs update_airborne_object_with_land_timer and clears the action counter. */
void initialize_threshold_interaction_action(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    record->action_callback = update_airborne_object_with_land_timer;
    record->timer = 0;
}

/* Selects type_six_action_handler_table, installs update_countdown_and_fallback, and sets the action count to 6. */
void initialize_action_object_type_six(TownPlayerRecord *record, ObjectPosition *ptr, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(type_six_action_handler_table, record, sprite);
    record->action_callback = update_countdown_and_fallback;
    record->timer = 6;
}

/*
 * Selects action_object_handler_table and installs update_airborne_object_with_land_effects as the object
 * callback.
 */
void initialize_action_object(TownPlayerRecord *record, ObjectPosition *ptr, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_handler_table, record, sprite);
    record->action_callback = update_airborne_object_with_land_effects;
}

/*
 * Stores the shared angle, selects movement_action_direction_frames, and installs update_actor_movement_actions with
 * count 6.
 */
void initialize_movement_actions(TownPlayerRecord *record, s32 setup_arg, SpriteFrameState *sprite, s32 setup_extra) {
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(movement_action_direction_frames, record, sprite);
    record->action_callback = update_actor_movement_actions;
    record->timer = 6;
}

/*
 * Plays sound 0x50B, stores the shared angle, selects input_action_direction_frames, and installs
 * update_actor_input_actions.
 */
void initialize_action_object_and_play_sound(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(0x50B);
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(input_action_direction_frames, record, sprite);
    record->action_callback = update_actor_input_actions;
}

/* Selects D_800D0118 and installs dispatch_actor_interaction_with_fallback with count 6. */
void initialize_interaction_fallback_action(TownPlayerRecord *state, ObjectPosition *unused, SpriteFrameState *context) {
    dispatch_selected_entry_if_nonzero(interaction_fallback_entries, state, context);
    state->action_callback = dispatch_actor_interaction_with_fallback;
    state->timer = 6;
}

/*
 * Plays sound 0x511, selects counted_action_handler_table, and installs
 * update_actor_with_interaction_state with count 6.
 */
void initialize_action_object_with_counter(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(0x511);
    dispatch_selected_entry_if_nonzero(counted_action_handler_table, record, sprite);
    record->action_callback = update_actor_with_interaction_state;
    record->timer = 6;
}

/* Selects movement_action_handler_table and installs update_actor_movement_and_interaction. */
void initialize_actor_movement_interaction_action(TownPlayerRecord *state, ObjectPosition *unused, SpriteFrameState *context) {
    dispatch_selected_entry_if_nonzero(movement_action_handler_table, state, context);
    state->action_callback = update_actor_movement_and_interaction;
}

/*
 * Sets the step sound timer to 6, stores the shared angle, selects position_interaction_direction_frames, and installs
 * update_actor_position_and_interaction.
 */
void initialize_actor_position_interaction_action(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    record->step_sound_timer = 6;
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, record, sprite);
    record->action_callback = update_actor_position_and_interaction;
}

/*
 * Dispatches the mode-selected sound, sets the position's height step to 0xFFEF0000, selects input_object_direction_frames, and installs
 * update_town_object_from_input.
 */
void initialize_input_driven_scene_object(TownPlayerRecord *record, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(input_object_direction_frames, record, sprite);
    record->action_callback = update_town_object_from_input;
}

/* Selects D_800D0148 and installs update_threshold_object_with_interaction. */
void initialize_threshold_interaction_object(TownPlayerRecord *record, ObjectPosition *unused, SpriteFrameState *context) {
    dispatch_selected_entry_if_nonzero(threshold_interaction_entries, record, context);
    record->action_callback = update_threshold_object_with_interaction;
}

/* Selects action_object_handler_table and installs update_actor_movement_with_radial_effects. */
void init_radial_effects_action(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_handler_table, record, sprite);
    record->action_callback = update_actor_movement_with_radial_effects;
}

/*
 * Stores the shared angle, selects countdown_action_handler_table, and installs
 * update_ground_countdown_unless_busy with count 6.
 */
void initialize_busy_checked_countdown_action(TownPlayerRecord *state, ObjectPosition *argument, SpriteFrameState *sprite) {
    store_input_angle(state);
    dispatch_selected_entry_if_nonzero(countdown_action_handler_table, state, sprite);
    state->action_callback = update_ground_countdown_unless_busy;
    state->timer = 6;
}

/* Installs update_actor_interaction_actions and sets the action counter to 0x13. */
void install_actor_interaction_handler(TownPlayerRecord *record) {
    record->action_callback = update_actor_interaction_actions;
    record->timer = 0x13;
}
