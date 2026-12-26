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


/* Apply pending actor updates and handle input-driven state transitions. */
void apply_pending_actor_updates(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s16 pending_delta = actor->hp_delta;
    GameWork *input_state = &g_game_work;

    if (pending_delta < 0) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        run_saved_actor_action(&player->actor, position, sprite, actor);
        return;
    }

    if (pending_delta > 0) {
        apply_pending_byte_increase(&player->actor, position, sprite, actor);
    }

    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (input_state->buttons & PAD_SQUARE)) {
        actor->action_param = 2;
        dungeon_menu_action_state.argument = 2;
        begin_player_menu_action(&player->actor, position, sprite, create_animated_selection_menu_owner);
        selected_item_record_alias.subject.item = NULL;
        player->wait_object = 0;
        player->selected_familiar = 0;
        return;
    }

    if (player->actor.action_id != PLAYER_STATE_FROG_ASLEEP &&
        (actor->flags1C & ACTOR_ASLEEP)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        finish_paralyzed_actor_action(&player->actor, position, sprite, actor);
    }
}
