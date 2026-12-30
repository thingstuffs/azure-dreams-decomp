#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"

#include "dungeon/player/object.h"
#include "dungeon/player/input.h"
#include "engine/menu.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"

/* Stop and center the player, handle damage or healing, then check for a menu request or the start of sleep. */
void handle_sleeping_player_input(PlayerRecord *controller, ObjectPosition *motion, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    s16 hp_delta;
    GameWork *input_state = &g_game_work;

    motion->velocity_x.v = motion->velocity_y.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    hp_delta = actor->creature.hp_delta;
    if ((hp_delta < 0) || (controller->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_damage_reaction(controller, motion, sprite, actor);
        return;
    }
    if (hp_delta > 0) {
        apply_pending_byte_increase(controller, motion, sprite, actor);
    }
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && !(g_dungeon_status.flags & TURN_INPUT_HELD) &&
        (input_state->controller.held & PAD_SQUARE)) {
        actor->creature.action_param = MENU_ACTOR_PLAYER;
        dungeon_menu_action_state.argument = MENU_ACTOR_PLAYER;
        begin_player_menu_action(&controller->actor, motion, sprite, &create_animated_selection_menu_owner);
        selected_item_record_alias.subject.item = NULL;
        controller->wait_object = NULL;
        controller->selected_familiar = NULL;
        return;
    }
    if ((controller->actor.action_id != ACTOR_STATE_ASLEEP) && (actor->creature.state_flags & ACTOR_ASLEEP)) {
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        begin_player_sleep_action(controller, motion, sprite, actor);
    }
}
