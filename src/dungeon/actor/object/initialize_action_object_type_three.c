/* Actor action initializers that select handlers, counters, facing values, and sounds.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/player/object.h"
#include "dungeon/actor/object.h"
#include "town/player/record.h"
#include "town/player/input.h"
#include "town.h"


/*
 * Selects expiring_movement_direction_frames, installs update_movement_and_expire_state, and sets the
 * action count to 3.
 */
void initialize_action_object_type_three(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    player->action_callback = update_movement_and_expire_state;
    player->timer = 3;
}

/*
 * Dispatches the mode-selected sound, sets the position's height step to 17 units upward, selects action_state_direction_frames, and installs
 * update_actor_and_dispatch_state with count zero.
 */
void initialize_actor_action_state(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = WORLD_UNITS(-17);
    dispatch_selected_entry_if_nonzero(action_state_direction_frames, player, sprite);
    player->action_callback = update_actor_and_dispatch_state;
    player->timer = 0;
}

/* Installs update_airborne_object_with_land_timer and clears the action counter. */
void initialize_threshold_interaction_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    player->action_callback = update_airborne_object_with_land_timer;
    player->timer = 0;
}

/* Selects landing_direction_frames, installs update_countdown_and_fallback, and sets the action count to 6. */
void initialize_action_object_type_six(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(landing_direction_frames, player, sprite);
    player->action_callback = update_countdown_and_fallback;
    player->timer = 6;
}

/*
 * Selects action_object_direction_frames and installs update_airborne_object_with_land_effects as the object
 * callback.
 */
void initialize_action_object(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    player->action_callback = update_airborne_object_with_land_effects;
}

/*
 * Stores the shared angle, selects movement_action_direction_frames, and installs update_actor_movement_actions with
 * count 6.
 */
void initialize_movement_actions(TownPlayerRecord *player, s32 setup_arg, SpriteFrameState *sprite, s32 setup_extra) {
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(movement_action_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_actions;
    player->timer = 6;
}

/*
 * Plays sound 0x50B, stores the shared angle, selects input_action_direction_frames, and installs
 * update_actor_input_actions.
 */
void initialize_action_object_and_play_sound(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(0x50B);
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(input_action_direction_frames, player, sprite);
    player->action_callback = update_actor_input_actions;
}

/* Selects interaction_fallback_direction_frames and installs dispatch_actor_interaction_with_fallback with count 6. */
void initialize_interaction_fallback_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(interaction_fallback_direction_frames, player, sprite);
    player->action_callback = dispatch_actor_interaction_with_fallback;
    player->timer = 6;
}

/*
 * Plays sound 0x511, selects pick_up_direction_frames, and installs
 * update_actor_with_interaction_state with count 6.
 */
void initialize_action_object_with_counter(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(AUDIO_PICK_UP);
    dispatch_selected_entry_if_nonzero(pick_up_direction_frames, player, sprite);
    player->action_callback = update_actor_with_interaction_state;
    player->timer = 6;
}

/* Selects movement_interaction_direction_frames and installs update_actor_movement_and_interaction. */
void initialize_actor_movement_interaction_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(movement_interaction_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_and_interaction;
}

/*
 * Sets the step sound timer to 6, stores the shared angle, selects position_interaction_direction_frames, and installs
 * update_actor_position_and_interaction.
 */
void initialize_actor_position_interaction_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    player->step_sound_timer = 6;
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, player, sprite);
    player->action_callback = update_actor_position_and_interaction;
}

/*
 * Dispatches the mode-selected sound, sets the position's height step to 17 units upward, selects input_object_direction_frames, and installs
 * update_town_object_from_input.
 */
void initialize_input_driven_scene_object(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = WORLD_UNITS(-17);
    dispatch_selected_entry_if_nonzero(input_object_direction_frames, player, sprite);
    player->action_callback = update_town_object_from_input;
}

/* Selects threshold_interaction_direction_frames and installs update_threshold_object_with_interaction. */
void initialize_threshold_interaction_object(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(threshold_interaction_direction_frames, player, sprite);
    player->action_callback = update_threshold_object_with_interaction;
}

/* Selects action_object_direction_frames and installs update_actor_movement_with_radial_effects. */
void init_radial_effects_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_with_radial_effects;
}

/*
 * Stores the shared angle, selects throw_direction_frames, and installs
 * update_ground_countdown_unless_busy with count 6.
 */
void initialize_busy_checked_countdown_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(throw_direction_frames, player, sprite);
    player->action_callback = update_ground_countdown_unless_busy;
    player->timer = 6;
}

/* Installs update_actor_interaction_actions and sets the action counter to 0x13. */
void install_actor_interaction_handler(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    player->action_callback = update_actor_interaction_actions;
    player->timer = 0x13;
}
