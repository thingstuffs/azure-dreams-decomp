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
#include "dungeon/player/menu_action_data.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"


/* Apply pending actor updates and handle input-driven state transitions. */
void apply_pending_actor_updates(ActorRecord *controller, ObjectPosition *move_state, SpriteFrameState *entity, ActorRecord *actor)
{
    PlayerRecord *player = (PlayerRecord *)controller;
    s16 pending_delta = actor->hp_delta;
    GameWork *input_state = &g_game_work;

    if (pending_delta < 0) {
        entity->flags &= ~SPRITE_ANIM_PAUSED;
        run_saved_actor_action(controller, move_state, entity, actor);
        return;
    }

    if (pending_delta > 0) {
        apply_pending_byte_increase(controller, move_state, entity, actor);
    }

    if (!(GAME_STATE->log.head.flags & 1) && (input_state->buttons & PAD_SQUARE)) {
        actor->unk_8A = 2;
        dungeon_menu_action_state.argument = 2;
        begin_player_menu_action(controller, move_state, entity, create_animated_selection_menu_owner);
        selected_item_record_alias.item = NULL;
        player->wait_object = 0;
        player->selected_familiar = 0;
        return;
    }

    if (controller->action_id != 0x3A &&
        (actor->flags1C & ACTOR_ASLEEP)) {
        entity->flags &= ~SPRITE_ANIM_PAUSED;
        finish_paralyzed_actor_action(controller, move_state, entity, actor);
    }
}
