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
#include "records/Rec_D_80082E80.h"
#include "dungeon/player.h"

#include "dungeon/player/object.h"
#include "dungeon/player/input.h"
#include "engine/menu.h"
#include "dungeon/player/menu_action_data.h"
#include "shared/pad_state.h"

/* Reset movement and dispatch actor actions based on state and input flags. */
void handle_sleeping_player_input(PlayerRecord *controller, ObjectPosition *move_state, SpriteFrameState *entity,
    ActorRecord *actor) {
    s16 action_state;
    GameWork *input_state = &g_game_work;

    move_state->velocity_y.v = 0;
    move_state->velocity_x.v = 0;
    set_record_integer_tile_center(move_state, entity->tile_x, entity->tile_y);
    action_state = actor->hp_delta;
    if ((action_state < 0) || (controller->damage_reaction_flags & 1)) {
        entity->flags = (u16)(entity->flags & ~SPRITE_ANIM_PAUSED);
        begin_player_damage_reaction(controller, move_state, entity, actor);
        return;
    }
    if (action_state > 0) {
        apply_pending_byte_increase(controller, move_state, entity, actor);
    }
    if (!(GAME_STATE->log.head.flags & 1) && !(g_dungeon_status.flags & 4) && (((s32)input_state->buttons) & PAD_SQUARE)) {
        actor->unk_8A = 2;
        dungeon_menu_action_state.argument = 2;
        begin_player_menu_action(&controller->actor, move_state, entity, &create_animated_selection_menu_owner);
        selected_item_record_alias.item = NULL;
        controller->wait_object = 0;
        controller->selected_familiar = 0;
        return;
    }
    if ((controller->actor.action_id != 0xD) && (actor->flags1C & ACTOR_ASLEEP)) {
        entity->flags = (u16)(entity->flags & ~SPRITE_ANIM_PAUSED);
        begin_player_sleep_action(controller, move_state, entity, actor);
    }
}
