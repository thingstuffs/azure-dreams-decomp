#include "common.h"
#include "shared/game_state.h"

#include "engine/scene.h"
#include "sdk/libc.h"
#include "slus/data.h"
#include "shared/entity.h"



/* Clear the memory region and copy defaults while preserving six saved fields. */
void reset_game_state_preserving_session_fields(void)
{
    GameState *game = GAME_STATE;
    u8 saved_toggle_flags;
    u32 kept_option_color;
    u8 saved_draw_mode;
    u8 saved_message_speed;
    u16 familiar_direction;
    u16 familiar_ai_mode;


    saved_toggle_flags = GAME_STATE->options.toggle_flags;
    kept_option_color = GAME_STATE->options.option_color;
    saved_draw_mode = GAME_STATE->options.draw_mode;
    saved_message_speed = GAME_STATE->message_speed;
    familiar_direction = GAME_STATE->familiar_direction[COLLAR_SLOT_RED];
    familiar_ai_mode = GAME_STATE->familiar_ai_mode[COLLAR_SLOT_RED];

    /* The resident block ends before the unused card image tail. */
    bzero(game, sizeof(*game));

    memcpy(game->player_name, session_default_player_name, sizeof(SessionResetDefaultPair));
    memcpy(game->kewne_name, session_default_kewne_name, sizeof(SessionResetDefaults));

    GAME_STATE->options.toggle_flags = saved_toggle_flags;
    GAME_STATE->options.option_color = kept_option_color;
    GAME_STATE->options.draw_mode = saved_draw_mode;
    GAME_STATE->message_speed = saved_message_speed;
    GAME_STATE->familiar_direction[COLLAR_SLOT_RED] = familiar_direction;
    GAME_STATE->familiar_ai_mode[COLLAR_SLOT_RED] = familiar_ai_mode;
}
