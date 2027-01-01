/* Actor action initializers that select handlers, counters, facing values, and sounds.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */
#include "town/player/begin_town_player_actions.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/player/object.h"
#include "dungeon/actor/object.h"
#include "town/player/record.h"
#include "town/player/input.h"
#include "town.h"

void begin_player_movement_for_three_ticks(TownPlayerRecord *player, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    player->action_callback = update_player_jump_wind_up;
    player->timer = 3;
}

/*
 * Plays the jump sound (another while overlay_height_in_range is set), sets an upward speed of 17 units,
 * selects action_state_direction_frames, and installs steer_player_jump_to_apex with count zero.
 */
void begin_town_player_jump(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = WORLD_UNITS(-17);
    dispatch_selected_entry_if_nonzero(action_state_direction_frames, player, sprite);
    player->action_callback = steer_player_jump_to_apex;
    player->timer = 0;
}

/* Installs update_player_fall_until_landing and clears the action counter. */
void begin_player_fall_after_jump(TownPlayerRecord *player, ObjectPosition *unused_position,
                                  SpriteFrameState *unused_sprite) {
    player->action_callback = update_player_fall_until_landing;
    player->timer = 0;
}

void begin_six_tick_player_landing(TownPlayerRecord *player, ObjectPosition *unused_position,
                                   SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(landing_direction_frames, player, sprite);
    player->action_callback = handle_interactions_until_idle_timeout;
    player->timer = 6;
}

/* Select action_object_direction_frames and install update_airborne_object_with_land_effects as the town player's
 * action callback. */
void init_action_object(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    player->action_callback = update_airborne_object_with_land_effects;
}

/*
 * Faces the player the way the pad points (if it does), selects movement_action_direction_frames, and installs
 * update_actor_movement_actions with count 6.
 */
void init_movement_action(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(movement_action_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_actions;
    player->timer = 6;
}

/* Play sound 0x50B and face the input direction relative to the camera if one was given. Start the action with
 * input_action_direction_frames and update_actor_input_actions. */
void begin_town_player_input_action(TownPlayerRecord *player, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    SD_Call(AUDIO_PUSH);
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(input_action_direction_frames, player, sprite);
    player->action_callback = update_actor_input_actions;
}

/* Selects interaction_fallback_direction_frames and installs dispatch_actor_interaction_with_fallback with count 6. */
void init_interaction_fallback_action(TownPlayerRecord *player, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(interaction_fallback_direction_frames, player, sprite);
    player->action_callback = dispatch_actor_interaction_with_fallback;
    player->timer = 6;
}

/*
 * Starts the town player's pick-up: plays the pick-up sound, shows the pick-up frames and hands over to
 * update_actor_with_interaction_state.
 */
void begin_town_player_pickup(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    SD_Call(AUDIO_PICK_UP);
    dispatch_selected_entry_if_nonzero(pick_up_direction_frames, player, sprite);
    player->action_callback = update_actor_with_interaction_state;
    player->timer = 6;
}

/* Puts the town player into the standing state with a carried object: its pose and
 * update_actor_movement_and_interaction. */
void begin_town_player_carry(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(movement_interaction_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_and_interaction;
}

/* Sets the step sound timer to six and updates the player's facing if a direction is held. Selects the interaction
 * frames and starts update_actor_position_and_interaction. */
void begin_town_walk_while_carrying(TownPlayerRecord *player, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    player->step_sound_timer = 6;
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, player, sprite);
    player->action_callback = update_actor_position_and_interaction;
}

/* Play the sound chosen by the height flag and jump upward at 17 units per tick while carrying. Use
 * input_object_direction_frames and steer_rising_player_and_check_throw. */
void begin_town_jump_while_carrying(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = WORLD_UNITS(-17);
    dispatch_selected_entry_if_nonzero(input_object_direction_frames, player, sprite);
    player->action_callback = steer_rising_player_and_check_throw;
}

/* Starts the town player's fall: its direction frames and update_threshold_object_with_interaction. */
void begin_town_player_fall(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(threshold_interaction_direction_frames, player, sprite);
    player->action_callback = update_threshold_object_with_interaction;
}

/* Selects action_object_direction_frames and installs update_actor_movement_with_radial_effects. */
void begin_town_fall_while_carrying(TownPlayerRecord *player, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(action_object_direction_frames, player, sprite);
    player->action_callback = update_actor_movement_with_radial_effects;
}

/* Face the camera-adjusted input direction if given and select throw_direction_frames. Start the player's slide
 * after the throw with six ticks on the timer. */
void begin_town_player_throw(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(throw_direction_frames, player, sprite);
    player->action_callback = update_player_slide_until_actions_resume;
    player->timer = 6;
}

/* Installs update_actor_interaction_actions and sets the action counter to 19. */
void install_actor_interaction_handler(TownPlayerRecord *player, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite) {
    player->action_callback = update_actor_interaction_actions;
    player->timer = 19;
}
