#include "common.h"
#include "shared/game_state.h"
#include "engine/menu.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "dungeon/player.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"

/* For the sleeping frog player, start a hit reaction on damage or apply healing. Outside playback, holding Square
 * requests the menu if the floor allows it. */
void handle_sleeping_frog_input(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s16 pending_delta = actor->creature.hp_delta;
    GameWork *input_state = &g_game_work;

    if (pending_delta < 0) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_frog_hit_reaction(&player->actor, position, sprite, actor);
        return;
    }

    if (pending_delta > 0) {
        apply_pending_byte_increase(&player->actor, position, sprite, actor);
    }

    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (input_state->controller.held & PAD_SQUARE)) {
        actor->creature.action_param = MENU_ACTOR_PLAYER;
        dungeon_menu_action_state.argument = MENU_ACTOR_PLAYER;
        begin_player_menu_action(&player->actor, position, sprite, create_animated_selection_menu_owner);
        selected_item_record_alias.subject.item = NULL;
        player->wait_object = NULL;
        player->selected_familiar = NULL;
        return;
    }

    if (player->actor.action_id != PLAYER_STATE_FROG_ASLEEP &&
        (actor->creature.state_flags & ACTOR_ASLEEP)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_frog_sleep(&player->actor, position, sprite, actor);
    }
}
