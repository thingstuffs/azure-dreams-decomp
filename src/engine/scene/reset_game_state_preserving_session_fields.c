#include "common.h"
#include "shared/game_state.h"

#include "engine/scene.h"
#include "sdk/libc.h"
#include "slus/data.h"



/* Clear the memory region and copy defaults while preserving six saved fields. */
void reset_game_state_preserving_session_fields(void)
{
    GameState *page = GAME_STATE;
    u8 saved_3186;
    u32 saved_3180;
    u8 saved_3184;
    u8 saved_2d6e;
    u16 familiar_direction;
    u16 familiar_ai_mode;


    saved_3186 = GAME_STATE->options.toggle_flags;
    saved_3180 = GAME_STATE->options.option_color;
    saved_3184 = GAME_STATE->options.draw_mode;
    saved_2d6e = GAME_STATE->message_speed;
    familiar_direction = GAME_STATE->familiar_direction[0];
    familiar_ai_mode = GAME_STATE->familiar_ai_mode[0];

    /* The resident block ends before the unused card image tail. */
    bzero(page, sizeof(*page));

    memcpy(page->player_name, session_reset_default_pair, sizeof(SessionResetDefaultPair));
    memcpy(page->kewne_name, session_reset_default_block, sizeof(SessionResetDefaults));

    GAME_STATE->options.toggle_flags = saved_3186;
    GAME_STATE->options.option_color = saved_3180;
    GAME_STATE->options.draw_mode = saved_3184;
    GAME_STATE->message_speed = saved_2d6e;
    GAME_STATE->familiar_direction[0] = familiar_direction;
    GAME_STATE->familiar_ai_mode[0] = familiar_ai_mode;
}
